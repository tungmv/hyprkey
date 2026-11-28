#include "Engine.h"

#include <cstddef>
#include <string>

#include "KeycodeMap.h"

namespace HyprKey {

namespace {

/// Number of characters (UTF-8 aware) in `text`.
int charCount(const std::string& text) {
    int count = 0;
    for (unsigned char byte : text) {
        if ((byte & 0xC0) != 0x80) {
            ++count;
        }
    }
    return count;
}

/// Remove `count` characters (UTF-8 aware) from the end of `text`.
std::string dropLastChars(const std::string& text, int count) {
    std::string result = text;
    for (int i = 0; i < count && !result.empty(); ++i) {
        std::size_t end = result.size();
        while (end > 0 &&
               (static_cast<unsigned char>(result[end - 1]) & 0xC0) == 0x80) {
            --end;
        }
        if (end > 0) {
            --end;
        }
        result.erase(end);
    }
    return result;
}

} // namespace

HyprKeyEngine::HyprKeyEngine(fcitx::Instance* instance)
    : instance_(instance),
      factory_([](fcitx::InputContext& ic) { return new HyprKeyState(&ic); }) {
    RustBridge::initialize();
    applyConfig();
    RustBridge::clearAll();
    instance_->inputContextManager().registerProperty("goNhanhState", &factory_);
    HYPRKEY_INFO() << "HyprKey engine initialized";
}

HyprKeyEngine::~HyprKeyEngine() { HYPRKEY_INFO() << "HyprKey engine destroyed"; }

void HyprKeyEngine::reloadConfig() { applyConfig(); }

void HyprKeyEngine::setConfig(const fcitx::RawConfig& config) {
    config_.load(config, true);
    fcitx::safeSaveAsIni(config_, "conf/hyprkey.conf");
    applyConfig();
}

void HyprKeyEngine::applyConfig() {
    currentMethod_ = *config_.method == HyprKeyMethod::VNI ? InputMethod::VNI
                                                          : InputMethod::Telex;
    RustBridge::setMethod(currentMethod_);
    RustBridge::setEnabled(true);
    RustBridge::setOptions(*config_.englishAutoRestore, *config_.escRestore,
                           *config_.modernTone, *config_.autoCapitalize,
                           *config_.allowForeignConsonants,
                           *config_.skipWShortcut, *config_.bracketShortcut,
                           *config_.freeTone);
}

void HyprKeyEngine::updatePreeditPanel(fcitx::InputContext* ic,
                                       const std::string& text) {
    fcitx::Text preedit;
    if (!text.empty()) {
        preedit.append(text, fcitx::TextFormatFlag::Underline);
    }
    preedit.setCursor(text.size());
    ic->inputPanel().setClientPreedit(preedit);
    ic->updatePreedit();
    ic->updateUserInterface(fcitx::UserInterfaceComponent::InputPanel);
}

void HyprKeyEngine::showText(fcitx::InputContext* ic, HyprKeyState* state,
                            const std::string& text) {
    state->setPreedit(text);

    if (state->useClientPreedit()) {
        updatePreeditPanel(ic, text);
        return;
    }

    // Clients without preedit support only see committed text, so the composing
    // word is written out and rewritten in place on every change.
    const std::string& shown = state->committedText();
    if (shown == text) {
        return;
    }
    const int previous = charCount(shown);
    if (previous > 0) {
        ic->deleteSurroundingText(-previous, previous);
    }
    if (!text.empty()) {
        ic->commitString(text);
    }
    state->setCommittedText(text);
}

void HyprKeyEngine::finishText(fcitx::InputContext* ic, HyprKeyState* state,
                               bool keepText) {
    const std::string text = state->preedit();

    if (state->useClientPreedit()) {
        if (!text.empty() && keepText) {
            // The preedit is only a preview: the word has to be committed.
            ic->commitString(text);
        }
        updatePreeditPanel(ic, std::string());
    } else {
        const int shown = charCount(state->committedText());
        if (!keepText && shown > 0) {
            ic->deleteSurroundingText(-shown, shown);
        }
    }

    state->clearPreedit();
    state->setCommittedText(std::string());
}

bool HyprKeyEngine::deleteClientText(fcitx::InputContext* ic,
                                     HyprKeyState* state,
                                     unsigned int backspace) {
    const std::string buffer = RustBridge::buffer();

    if (!ic->capabilityFlags().test(fcitx::CapabilityFlag::SurroundingText)) {
        // The client deletes the character itself. Drop the word the engine
        // just restored so it cannot rewrite text the screen no longer has.
        RustBridge::clearAll();
        state->clearPreedit();
        state->setCommittedText(std::string());
        return false;
    }

    // Delete the separator the client typed, then take the restored word back
    // over so the following backspaces edit it instead of appending to it.
    ic->deleteSurroundingText(-static_cast<int>(backspace), backspace);
    if (state->useClientPreedit()) {
        const int length = charCount(buffer);
        if (length > 0) {
            ic->deleteSurroundingText(-length, length);
        }
        state->setPreedit(buffer);
        updatePreeditPanel(ic, buffer);
    } else {
        state->setPreedit(buffer);
        state->setCommittedText(buffer);
    }
    return true;
}

void HyprKeyEngine::activate(const fcitx::InputMethodEntry&, fcitx::InputContextEvent& event) {
    auto* ic = event.inputContext();
    auto* state = ic ? getState(ic) : nullptr;
    RustBridge::clearAll();
    if (state) {
        state->reset();
        state->setUseClientPreedit(
            ic->capabilityFlags().test(fcitx::CapabilityFlag::Preedit));
    }
}

void HyprKeyEngine::deactivate(const fcitx::InputMethodEntry&, fcitx::InputContextEvent& event) {
    auto* ic = event.inputContext();
    auto* state = ic ? getState(ic) : nullptr;
    RustBridge::clearAll();
    if (state) {
        finishText(ic, state, /*keepText=*/true);
    }
}

void HyprKeyEngine::reset(const fcitx::InputMethodEntry&, fcitx::InputContextEvent& event) {
    auto* ic = event.inputContext();
    auto* state = ic ? getState(ic) : nullptr;
    RustBridge::clearAll();
    if (state) {
        finishText(ic, state, /*keepText=*/true);
    }
}

void HyprKeyEngine::keyEvent(const fcitx::InputMethodEntry&, fcitx::KeyEvent& keyEvent) {
    if (keyEvent.isRelease()) {
        return;
    }

    auto* ic = keyEvent.inputContext();
    auto* state = getState(ic);
    if (!state) {
        return;
    }

    state->setUseClientPreedit(
        ic->capabilityFlags().test(fcitx::CapabilityFlag::Preedit));

    // Never compose in password or otherwise sensitive fields.
    if (ic->capabilityFlags().testAny(
            fcitx::CapabilityFlags{fcitx::CapabilityFlag::Password,
                                   fcitx::CapabilityFlag::Sensitive})) {
        RustBridge::clearAll();
        finishText(ic, state, /*keepText=*/false);
        return;
    }

    const fcitx::Key key = keyEvent.key();
    const fcitx::KeyStates states = key.states();

    // Ctrl/Alt/Super shortcuts: finish the word, then let the client take the key.
    if (states.testAny(fcitx::KeyStates{fcitx::KeyState::Ctrl,
                                        fcitx::KeyState::Alt,
                                        fcitx::KeyState::Super})) {
        RustBridge::clearAll();
        finishText(ic, state, /*keepText=*/true);
        return;
    }

    if (key.isModifier()) {
        return;
    }

    const uint32_t keysym = key.sym();

    // The keysym already reflects Shift and CapsLock (Shift+a arrives as 'A'), so
    // the case of the symbol is the reliable source of truth for caps. Shift is
    // derived from the symbol too: a shifted punctuation key arrives as '!', '<',
    // '?' … and the engine needs to know that to treat it as a break character.
    const bool caps = keysym >= XKB_KEY_A && keysym <= XKB_KEY_Z;
    const bool shift = KeycodeMap::isShiftedSymbol(keysym);

    HYPRKEY_DEBUG() << "key sym=" << keysym << " caps=" << caps
                    << " shiftState=" << states.test(fcitx::KeyState::Shift);

    const uint16_t keycode = KeycodeMap::keysymToKeycode(keysym);
    if (keycode == KeycodeMap::EngineKey::UNKNOWN) {
        return;
    }

    const bool composing = !state->preedit().empty();
    const KeyResult result = RustBridge::processKey(keycode, caps, false, shift);

    // The composed word after this keystroke.
    std::string text;
    if (result.send) {
        text = dropLastChars(state->preedit(), result.backspace) + result.text;
    } else {
        text = RustBridge::buffer();
    }

    if (KeycodeMap::isBreakKey(keysym)) {
        if (result.send) {
            // A shortcut already contains the trigger key ("vn" + space →
            // "Việt Nam "), so the key itself must not reach the client.
            if (result.keyConsumed) {
                showText(ic, state, text);
                finishText(ic, state, /*keepText=*/true);
                keyEvent.filterAndAccept();
                return;
            }
            // English auto-restore or ESC restore: rewrite what is on screen.
            showText(ic, state, text);
        }
        finishText(ic, state, /*keepText=*/true);
        return; // the client types the boundary character itself
    }

    if (result.send || text != state->preedit()) {
        if (keysym == XKB_KEY_BackSpace && !composing && result.send &&
            result.backspace > 0) {
            // Nothing is composed, so the backspace the engine asked for refers
            // to a character the client typed itself (the space or punctuation
            // that ended the previous word). The engine has already pulled the
            // word back into its buffer, so the screen and the buffer must be
            // brought back in sync — otherwise the next backspace rewrites the
            // word instead of deleting from it ("nam " + BS BS → "namna").
            if (deleteClientText(ic, state, result.backspace)) {
                keyEvent.filterAndAccept();
            }
            return;
        }
        showText(ic, state, text);
        keyEvent.filterAndAccept();
        return;
    }

    if (composing && text.empty()) {
        // The last composed character was deleted; the backspace must not also
        // remove the character before the word.
        finishText(ic, state, /*keepText=*/true);
        keyEvent.filterAndAccept();
        return;
    }

    if (composing) {
        keyEvent.filterAndAccept();
    }
}

} // namespace HyprKey

FCITX_ADDON_FACTORY(HyprKey::HyprKeyEngineFactory);
