// Headless end-to-end tests for the HyprKey Fcitx5 addon.
//
// A real Fcitx5 Instance loads the built addon, and a recording InputContext
// stands in for the application. That exercises the whole key path — preedit
// updates, commit order, deleteSurroundingText — without needing a compositor,
// a terminal, or a display.
//
// Two client shapes are covered, because they take different code paths:
//   * a client that supports preedit (GTK/Qt text fields, Chromium)
//   * a client that does not (foot and other terminals), where the composition
//     has to be committed and rewritten with deleteSurroundingText

#include <fcitx-utils/eventdispatcher.h>
#include <fcitx-utils/key.h>
#include <fcitx-utils/keysym.h>
#include <fcitx-utils/log.h>
#include <fcitx/addonmanager.h>
#include <fcitx/inputcontext.h>
#include <fcitx/inputmethodengine.h>
#include <fcitx/inputmethodentry.h>
#include <fcitx/inputpanel.h>
#include <fcitx/instance.h>

#include <cstring>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

using namespace fcitx;

namespace {

int g_failures = 0;
int g_checks = 0;

struct Step {
    /// Keysym to press, e.g. "a", "space", "BackSpace", "Escape".
    const char* key;
};

/// Recording input context that keeps the text an application would show.
class RecordingContext : public InputContext {
public:
    RecordingContext(InputContextManager& manager, bool supportsPreedit,
                     bool supportsSurrounding)
        : InputContext(manager, "headless"), supportsPreedit_(supportsPreedit),
          supportsSurrounding_(supportsSurrounding) {
        created();
        CapabilityFlags flags{CapabilityFlag::FormattedPreedit};
        if (supportsSurrounding_) {
            flags |= CapabilityFlag::SurroundingText;
        }
        if (supportsPreedit_) {
            flags |= CapabilityFlag::Preedit;
        }
        setCapabilityFlags(flags);
    }
    ~RecordingContext() override { destroy(); }

    const char* frontend() const override { return "headless"; }

    void commitStringImpl(const std::string& text) override { text_ += text; }

    void deleteSurroundingTextImpl(int offset, unsigned int size) override {
        // Only "delete before the cursor" is meaningful for a test client.
        for (unsigned int i = 0; i < size && !text_.empty(); ++i) {
            std::size_t end = text_.size();
            while (end > 0 &&
                   (static_cast<unsigned char>(text_[end - 1]) & 0xC0) == 0x80) {
                --end;
            }
            if (end > 0) {
                --end;
            }
            text_.erase(end);
        }
        (void)offset;
    }

    void forwardKeyImpl(const ForwardKeyEvent&) override {}

    void updatePreeditImpl() override {
        const Text& preedit = inputPanel().clientPreedit();
        preedit_ = preedit.toString();
        preeditUnderlined_ = false;
        for (std::size_t i = 0; i < preedit.size(); ++i) {
            preeditUnderlined_ |=
                preedit.formatAt(static_cast<int>(i))
                    .test(TextFormatFlag::Underline);
        }
    }

    /// Type a character the input method did not handle.
    void typeByClient(const std::string& text) { text_ += text; }

    /// The client handles an unhandled BackSpace itself.
    void clientBackspace() {
        if (text_.empty()) {
            return;
        }
        std::size_t end = text_.size();
        while (end > 0 &&
               (static_cast<unsigned char>(text_[end - 1]) & 0xC0) == 0x80) {
            --end;
        }
        if (end > 0) {
            --end;
        }
        text_.erase(end);
    }

    /// What the user sees: committed text plus the preedit preview.
    std::string visible() const { return text_ + preedit_; }
    const std::string& committed() const { return text_; }
    const std::string& preedit() const { return preedit_; }
    bool preeditUnderlined() const { return preeditUnderlined_; }

private:
    bool supportsPreedit_;
    bool supportsSurrounding_;
    std::string text_;
    std::string preedit_;
    bool preeditUnderlined_ = false;
};

class Harness {
public:
    Harness(Instance& instance, InputMethodEngine* engine,
            InputMethodEntry& entry, bool supportsPreedit,
            bool supportsSurrounding)
        : instance_(instance),
          engine_(engine),
          entry_(entry),
          supportsPreedit_(supportsPreedit),
          supportsSurrounding_(supportsSurrounding) {
        open();
    }

    /// Press one key. When the engine does not accept it, the client types it
    /// itself — exactly what a Wayland client does with an unhandled key.
    void press(const std::string& name) {
        Key key(name);
        KeyEvent event(ic_.get(), key, false);
        engine_->keyEvent(entry_, event);
        if (!event.accepted()) {
            if (name == "BackSpace") {
                ic_->clientBackspace();
            } else {
                ic_->typeByClient(typedFor(name));
            }
        }
    }

    static std::string typedFor(const std::string& name) {
        if (name == "space") {
            return " ";
        }
        if (name == "Return" || name == "KP_Enter") {
            return "\n";
        }
        if (name == "comma") {
            return ",";
        }
        if (name == "period") {
            return ".";
        }
        if (name.size() == 1) {
            return name;
        }
        return std::string();  // Backspace/arrows/ESC: nothing to insert
    }

    void type(const std::string& text) {
        for (char ch : text) {
            switch (ch) {
            case '\b':
                press("BackSpace");
                break;
            case '\n':
                press("Return");
                break;
            case '\x1b':
                press("Escape");
                break;
            case ' ':
                press("space");
                break;
            default:
                press(std::string(1, ch));
                break;
            }
        }
    }

    std::string visible() const { return ic_->visible(); }
    const std::string& committed() const { return ic_->committed(); }
    const std::string& preedit() const { return ic_->preedit(); }
    bool preeditUnderlined() const { return ic_->preeditUnderlined(); }

    bool supportsPreedit() const { return supportsPreedit_; }

    /// Commit the current word through deactivate and start a fresh client,
    /// which is how a new line or a refocused field looks to the engine.
    void reset() {
        InputContextEvent out(ic_.get(), EventType::InputContextFocusOut);
        engine_->deactivate(entry_, out);
        ic_.reset();
        open();
    }

private:
    void open() {
        ic_ = std::make_unique<RecordingContext>(instance_.inputContextManager(),
                                                supportsPreedit_,
                                                supportsSurrounding_);
        ic_->focusIn();
        InputContextEvent event(ic_.get(), EventType::InputContextFocusIn);
        engine_->activate(entry_, event);
    }

    Instance& instance_;
    InputMethodEngine* engine_;
    InputMethodEntry& entry_;
    bool supportsPreedit_;
    bool supportsSurrounding_;
    std::unique_ptr<RecordingContext> ic_;
};

void expect(const std::string& label, const std::string& got,
            const std::string& want) {
    ++g_checks;
    if (got == want) {
        std::cout << "  ok   " << label << " → " << got << '\n';
        return;
    }
    ++g_failures;
    std::cout << "  FAIL " << label << " → got [" << got << "] want [" << want
              << "]\n";
}

void checkWord(Harness& harness, const std::string& client, const char* typed,
               const char* expected) {
    harness.reset();
    harness.type(typed);
    expect(std::string(client) + " " + typed, harness.visible(), expected);
}

void runCases(Instance& instance, const std::string& client) {
    auto* addon = instance.addonManager().addon("hyprkey", true);
    if (!addon) {
        std::cerr << "the hyprkey addon is not available\n";
        std::exit(2);
    }
    auto* engine = dynamic_cast<InputMethodEngine*>(addon);
    if (!engine) {
        std::cerr << "the hyprkey addon is not an input method engine\n";
        std::exit(2);
    }

    InputMethodEntry entry("hyprkey", "hyprkey", "vi", "hyprkey");
    const bool withPreedit = client.rfind("preedit", 0) == 0;
    const bool withSurrounding = client.find("no-surround") == std::string::npos;
    Harness harness(instance, engine, entry, withPreedit, withSurrounding);

    std::cout << "\n== " << client << " client ==\n";

    // Telex composition: mark, tone, and the ư/ơ horn.
    checkWord(harness, client, "vieejt", "việt");
    checkWord(harness, client, "hoaf", "hoà");
    checkWord(harness, client, "nguwowif", "người");
    checkWord(harness, client, "dduowngf", "đường");
    checkWord(harness, client, "VIEEJT", "VIỆT");

    // English auto-restore: the raw word comes back instead of "tét".
    harness.reset();
    harness.type("textbook ");
    expect(client + " 'textbook '", harness.visible(), "textbook ");
    harness.reset();
    harness.type("expect ");
    expect(client + " 'expect '", harness.visible(), "expect ");

    // ESC restores exactly the keys that were typed.
    harness.reset();
    harness.type("user");
    harness.press("Escape");
    expect(client + " 'user' + ESC", harness.committed(), "user");

    // Backspace inside a composed word keeps the engine in sync with the screen.
    harness.reset();
    harness.type("vieejt");
    harness.press("BackSpace");
    expect(client + " 'vieejt' + BS", harness.visible(), "việ");
    harness.type("t");
    expect(client + " … + t", harness.visible(), "việt");

    // A break key commits the word and is typed by the client itself.
    harness.reset();
    harness.type("vieejt");
    harness.press("comma");
    expect(client + " 'vieejt,'", harness.committed(), "việt,");

    // Space commits without doubling up.
    harness.reset();
    harness.type("nam ");
    expect(client + " 'nam '", harness.visible(), "nam ");

    // The client's own characters are untouched when nothing is composed.
    harness.reset();
    harness.type("123 456");
    expect(client + " digits", harness.visible(), "123 456");

    // Backspace right after a word must delete the separator the client typed,
    // not be swallowed by the engine (regression: first BS was a no-op).
    harness.reset();
    harness.type("nam ");
    harness.press("BackSpace");
    expect(client + " 'nam ' + BS", harness.visible(), "nam");

    harness.reset();
    harness.type("nam ");
    harness.press("BackSpace");
    harness.press("BackSpace");
    expect(client + " 'nam ' + BS BS", harness.visible(), "na");

    harness.reset();
    harness.type("vieejt ");
    harness.press("BackSpace");
    expect(client + " 'vieejt ' + BS", harness.visible(), "việt");

    harness.reset();
    harness.type("vieejt ");
    harness.press("BackSpace");
    harness.press("BackSpace");
    expect(client + " 'vieejt ' + BS BS", harness.visible(), "việ");

    // Same for punctuation, which is typed by the client as well.
    harness.reset();
    harness.type("vieejt,");
    harness.press("BackSpace");
    expect(client + " 'vieejt,' + BS", harness.visible(), "việt");

    // A word with a tone mark, committed with Space: the first backspace must
    // delete only the space, the next ones the word (regression: foot showed
    // "bá bá" because the engine re-showed the restored word as a preedit).
    harness.reset();
    harness.type("bas ");
    harness.press("BackSpace");
    expect(client + " 'bas ' + BS", harness.visible(), "bá");

    harness.reset();
    harness.type("bas ");
    harness.press("BackSpace");
    harness.press("BackSpace");
    expect(client + " 'bas ' + BS BS", harness.visible(), "b");

    harness.reset();
    harness.type("bas ");
    harness.press("BackSpace");
    harness.press("BackSpace");
    harness.press("BackSpace");
    expect(client + " 'bas ' + BS x3", harness.visible(), "");

    // Shifted punctuation is a break character, and backspace deletes it.
    harness.reset();
    harness.type("a?");
    harness.press("BackSpace");
    expect(client + " 'a?' + BS", harness.visible(), "a");

    harness.reset();
    harness.type("a!");
    harness.press("BackSpace");
    expect(client + " 'a!' + BS", harness.visible(), "a");

    // Several backspaces inside one composed word stay in sync.
    harness.reset();
    harness.type("vieejt");
    harness.press("BackSpace");
    harness.press("BackSpace");
    expect(client + " 'vieejt' + BS BS", harness.visible(), "vi");

    if (withPreedit) {
        // A preedit-capable client sees the word as a preview first.
        harness.reset();
        harness.type("vieejt");
        expect(client + " preedit preview", harness.preedit(), "việt");
        expect(client + " preedit not committed", harness.committed(), "");
        expect(client + " preedit not underlined",
               harness.preeditUnderlined() ? "underlined" : "plain", "plain");
    }
}

} // namespace

int main(int argc, char** argv) {
    try {
        Instance instance(argc, argv);
        instance.addonManager().registerDefaultLoader(nullptr);

        EventDispatcher dispatcher;
        dispatcher.attach(&instance.eventLoop());
        bool ran = false;
        dispatcher.schedule([&]() {
            runCases(instance, "preedit");
            runCases(instance, "preedit-no-surround");
            runCases(instance, "plain");
            ran = true;
            instance.exit();
        });
        instance.exec();

        if (!ran) {
            std::cerr << "the harness never ran\n";
            return 2;
        }
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << '\n';
        return 2;
    }

    std::cout << '\n' << (g_checks - g_failures) << "/" << g_checks
              << " headless checks passed\n";
    return g_failures == 0 ? 0 : 1;
}
