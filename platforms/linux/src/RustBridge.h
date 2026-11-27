#ifndef HYPRKEY_RUST_BRIDGE_H
#define HYPRKEY_RUST_BRIDGE_H

#include <cstddef>
#include <cstdint>
#include <string>

// Keep synchronized with core/src/engine/buffer.rs::MAX.
constexpr std::size_t kImeResultCapacity = 256;

// Must match core/src/engine/mod.rs `#[repr(C)] pub struct Result`.
struct ImeResult {
    uint32_t chars[kImeResultCapacity];
    uint8_t action;
    uint8_t backspace;
    uint8_t count;
    uint8_t flags;
};

constexpr std::size_t kImeResultMetadataOffset =
    kImeResultCapacity * sizeof(uint32_t);
static_assert(offsetof(ImeResult, action) == kImeResultMetadataOffset,
              "ImeResult action offset must match Rust #[repr(C)] Result");
static_assert(sizeof(ImeResult) == kImeResultMetadataOffset + 4,
              "ImeResult size must match Rust Result");

enum class ImeAction : uint8_t { None = 0, Send = 1, Restore = 2 };

enum class InputMethod : uint8_t { Telex = 0, VNI = 1 };

extern "C" {
void ime_init();
ImeResult* ime_key_ext(uint16_t key, bool caps, bool ctrl, bool shift);
void ime_method(uint8_t method);
void ime_enabled(bool enabled);
void ime_skip_w_shortcut(bool skip);
void ime_bracket_shortcut(bool enabled);
void ime_esc_restore(bool enabled);
void ime_free_tone(bool enabled);
void ime_modern(bool modern);
void ime_english_auto_restore(bool enabled);
void ime_auto_capitalize(bool enabled);
void ime_allow_foreign_consonants(bool enabled);
void ime_clear();
void ime_clear_all();
int64_t ime_get_buffer(uint32_t* out, int64_t maxLen);
void ime_free(ImeResult* result);
void ime_add_shortcut(const char* trigger, const char* replacement);
void ime_remove_shortcut(const char* trigger);
void ime_clear_shortcuts();
}

/// One keystroke, translated from the Rust FFI result to UTF-8.
struct KeyResult {
    bool send = false;     ///< engine wants to replace text
    int backspace = 0;     ///< characters to delete before inserting `text`
    std::string text;      ///< replacement text
    bool keyConsumed = false;
};

class RustBridge {
public:
    static void initialize();
    static KeyResult processKey(uint16_t keyCode, bool caps, bool ctrl, bool shift);

    static void setMethod(InputMethod method);
    static void setEnabled(bool enabled);
    static void setOptions(bool englishAutoRestore, bool escRestore, bool modernTone,
                           bool autoCapitalize, bool allowForeignConsonants,
                           bool skipWShortcut, bool bracketShortcut, bool freeTone);

    static void clear();
    static void clearAll();

    /// Current composed buffer as UTF-8 (the preedit text).
    static std::string buffer();

    static void addShortcut(const std::string& trigger, const std::string& replacement);
    static void clearShortcuts();

    static std::string codePointToUtf8(uint32_t cp);

private:
    static bool initialized_;
};

#endif // HYPRKEY_RUST_BRIDGE_H
