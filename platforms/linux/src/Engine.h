#ifndef HYPRKEY_ENGINE_H
#define HYPRKEY_ENGINE_H

#include <fcitx-config/configuration.h>
#include <fcitx-config/enum.h>
#include <fcitx-config/iniparser.h>
#include <fcitx-utils/i18n.h>
#include <fcitx/addonfactory.h>
#include <fcitx/addonmanager.h>
#include <fcitx/inputcontext.h>
#include <fcitx/inputpanel.h>
#include <fcitx/inputmethodengine.h>
#include <fcitx/instance.h>
#include <fcitx/text.h>

#include <string>

#include "RustBridge.h"

FCITX_DEFINE_LOG_CATEGORY(hyprkey, "hyprkey");
#define HYPRKEY_DEBUG() FCITX_LOGC(hyprkey, Debug)
#define HYPRKEY_INFO() FCITX_LOGC(hyprkey, Info)
#define HYPRKEY_WARN() FCITX_LOGC(hyprkey, Warn)
#define HYPRKEY_ERROR() FCITX_LOGC(hyprkey, Error)

namespace HyprKey {

using fcitx::Option;
using fcitx::OptionWithAnnotation;

enum class HyprKeyMethod { Telex, VNI };
FCITX_CONFIG_ENUM_NAME_WITH_I18N(HyprKeyMethod, N_("Telex"), N_("VNI"));

FCITX_CONFIGURATION(
    HyprKeyConfig,
    OptionWithAnnotation<HyprKeyMethod, HyprKeyMethodI18NAnnotation> method{
        this, "InputMethod", _("Input method"), HyprKeyMethod::Telex};
    Option<bool> englishAutoRestore{
        this, "EnglishAutoRestore", _("Restore English words on space"),
        true};
    Option<bool> escRestore{
        this, "EscRestore", _("Escape restores the raw keystrokes"), true};
    Option<bool> modernTone{
        this, "ModernTone", _("Modern tone placement (hoà, thuý)"), true};
    Option<bool> autoCapitalize{
        this, "AutoCapitalize", _("Capitalize after . ! ? and Enter"), false};
    Option<bool> allowForeignConsonants{
        this, "AllowForeignConsonants", _("Accept z, w, j, f as initials"),
        false};
    Option<bool> skipWShortcut{
        this, "SkipWShortcut", _("Do not turn a lone w into ư"), false};
    Option<bool> bracketShortcut{
        this, "BracketShortcut", _("] types ư and [ types ơ"), true};
    Option<bool> freeTone{
        this, "FreeTone", _("Place tones without spelling validation"), false};);

/// Per-input-context composition state.
///
/// The engine keeps its own composed text and renders it as a preedit string,
/// so nothing ever has to be deleted from the client. That keeps composition
/// correct in clients (terminals, Chromium, Electron) where
/// deleteSurroundingText is unreliable or unsupported.
class HyprKeyState : public fcitx::InputContextProperty {
public:
    explicit HyprKeyState(fcitx::InputContext* ic) : ic_(ic) {}

    const std::string& preedit() const { return preedit_; }
    void setPreedit(std::string text) { preedit_ = std::move(text); }
    void clearPreedit() { preedit_.clear(); }

    /// Whether the client can render a preedit string itself.
    ///
    /// Terminals and some Electron/Chromium surfaces cannot; there the composed
    /// word is committed and rewritten in place instead.
    bool useClientPreedit() const { return useClientPreedit_; }
    void setUseClientPreedit(bool use) { useClientPreedit_ = use; }

    /// Text already handed to the client while no preedit was available.
    const std::string& committedText() const { return committedText_; }
    void setCommittedText(std::string text) { committedText_ = std::move(text); }

    void reset() {
        preedit_.clear();
        committedText_.clear();
    }

private:
    fcitx::InputContext* ic_;
    std::string preedit_;
    std::string committedText_;
    bool useClientPreedit_ = true;
};

class HyprKeyEngine : public fcitx::InputMethodEngineV2 {
public:
    explicit HyprKeyEngine(fcitx::Instance* instance);
    ~HyprKeyEngine() override;

    void activate(const fcitx::InputMethodEntry& entry,
                  fcitx::InputContextEvent& event) override;
    void deactivate(const fcitx::InputMethodEntry& entry,
                    fcitx::InputContextEvent& event) override;
    void keyEvent(const fcitx::InputMethodEntry& entry,
                  fcitx::KeyEvent& keyEvent) override;
    void reset(const fcitx::InputMethodEntry& entry,
               fcitx::InputContextEvent& event) override;

    const fcitx::Configuration* getConfig() const override { return &config_; }
    void setConfig(const fcitx::RawConfig& config) override;
    void reloadConfig() override;

private:
    void applyConfig();
    void updatePreeditPanel(fcitx::InputContext* ic, const std::string& text);
    void showText(fcitx::InputContext* ic, HyprKeyState* state,
                  const std::string& text);
    /// Delete a separator the client typed itself. Returns true when the engine
    /// performed the deletion (the key must be swallowed), false when the
    /// client has to handle the backspace.
    bool deleteClientText(fcitx::InputContext* ic, HyprKeyState* state,
                          unsigned int backspace);
    void finishText(fcitx::InputContext* ic, HyprKeyState* state, bool keepText);

    fcitx::Instance* instance_;
    fcitx::FactoryFor<HyprKeyState> factory_;
    HyprKeyConfig config_;
    InputMethod currentMethod_ = InputMethod::Telex;

    HyprKeyState* getState(fcitx::InputContext* ic) {
        return ic->propertyFor(&factory_);
    }
};

class HyprKeyEngineFactory : public fcitx::AddonFactory {
public:
    fcitx::AddonInstance* create(fcitx::AddonManager* manager) override {
        return new HyprKeyEngine(manager->instance());
    }
};

} // namespace HyprKey

#endif // HYPRKEY_ENGINE_H
