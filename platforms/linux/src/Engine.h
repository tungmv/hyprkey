#ifndef GONHANH_ENGINE_H
#define GONHANH_ENGINE_H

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

FCITX_DEFINE_LOG_CATEGORY(gonhanh, "gonhanh");
#define GONHANH_DEBUG() FCITX_LOGC(gonhanh, Debug)
#define GONHANH_INFO() FCITX_LOGC(gonhanh, Info)
#define GONHANH_WARN() FCITX_LOGC(gonhanh, Warn)
#define GONHANH_ERROR() FCITX_LOGC(gonhanh, Error)

namespace GoNhanh {

using fcitx::Option;
using fcitx::OptionWithAnnotation;

enum class GoNhanhMethod { Telex, VNI };
FCITX_CONFIG_ENUM_NAME_WITH_I18N(GoNhanhMethod, N_("Telex"), N_("VNI"));

FCITX_CONFIGURATION(
    GoNhanhConfig,
    OptionWithAnnotation<GoNhanhMethod, GoNhanhMethodI18NAnnotation> method{
        this, "InputMethod", _("Input method"), GoNhanhMethod::Telex};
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
class GoNhanhState : public fcitx::InputContextProperty {
public:
    explicit GoNhanhState(fcitx::InputContext* ic) : ic_(ic) {}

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

class GoNhanhEngine : public fcitx::InputMethodEngineV2 {
public:
    explicit GoNhanhEngine(fcitx::Instance* instance);
    ~GoNhanhEngine() override;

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
    void showText(fcitx::InputContext* ic, GoNhanhState* state,
                  const std::string& text);
    void finishText(fcitx::InputContext* ic, GoNhanhState* state, bool keepText);

    fcitx::Instance* instance_;
    fcitx::FactoryFor<GoNhanhState> factory_;
    GoNhanhConfig config_;
    InputMethod currentMethod_ = InputMethod::Telex;

    GoNhanhState* getState(fcitx::InputContext* ic) {
        return ic->propertyFor(&factory_);
    }
};

class GoNhanhEngineFactory : public fcitx::AddonFactory {
public:
    fcitx::AddonInstance* create(fcitx::AddonManager* manager) override {
        return new GoNhanhEngine(manager->instance());
    }
};

} // namespace GoNhanh

#endif // GONHANH_ENGINE_H
