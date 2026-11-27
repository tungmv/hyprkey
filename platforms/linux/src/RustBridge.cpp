#include "RustBridge.h"

#include <algorithm>

bool RustBridge::initialized_ = false;

void RustBridge::initialize() {
    if (initialized_) {
        return;
    }
    ime_init();
    initialized_ = true;
}

KeyResult RustBridge::processKey(uint16_t keyCode, bool caps, bool ctrl, bool shift) {
    if (!initialized_) {
        initialize();
    }

    KeyResult out;
    ImeResult* result = ime_key_ext(keyCode, caps, ctrl, shift);
    if (!result) {
        return out;
    }

    if (result->action == static_cast<uint8_t>(ImeAction::Send)) {
        out.send = true;
        out.backspace = result->backspace;
        out.keyConsumed = (result->flags & 0x01) != 0;
        const std::size_t count =
            std::min<std::size_t>(result->count, kImeResultCapacity);
        for (std::size_t i = 0; i < count; ++i) {
            if (result->chars[i] > 0) {
                out.text += codePointToUtf8(result->chars[i]);
            }
        }
    }

    ime_free(result);
    return out;
}

void RustBridge::setMethod(InputMethod method) {
    ime_method(static_cast<uint8_t>(method));
}

void RustBridge::setEnabled(bool enabled) { ime_enabled(enabled); }

void RustBridge::setOptions(bool englishAutoRestore, bool escRestore, bool modernTone,
                            bool autoCapitalize, bool allowForeignConsonants,
                            bool skipWShortcut, bool bracketShortcut, bool freeTone) {
    ime_english_auto_restore(englishAutoRestore);
    ime_esc_restore(escRestore);
    ime_modern(modernTone);
    ime_auto_capitalize(autoCapitalize);
    ime_allow_foreign_consonants(allowForeignConsonants);
    ime_skip_w_shortcut(skipWShortcut);
    ime_bracket_shortcut(bracketShortcut);
    ime_free_tone(freeTone);
}

void RustBridge::clear() { ime_clear(); }

void RustBridge::clearAll() { ime_clear_all(); }

std::string RustBridge::buffer() {
    if (!initialized_) {
        initialize();
    }
    uint32_t codepoints[kImeResultCapacity] = {0};
    const int64_t written = ime_get_buffer(codepoints, kImeResultCapacity);
    std::string text;
    for (int64_t i = 0; i < written; ++i) {
        text += codePointToUtf8(codepoints[i]);
    }
    return text;
}

void RustBridge::addShortcut(const std::string& trigger, const std::string& replacement) {
    ime_add_shortcut(trigger.c_str(), replacement.c_str());
}

void RustBridge::clearShortcuts() { ime_clear_shortcuts(); }

std::string RustBridge::codePointToUtf8(uint32_t cp) {
    std::string result;

    if (cp >= 0x110000 || (cp >= 0xD800 && cp <= 0xDFFF)) {
        return "\xEF\xBF\xBD"; // U+FFFD
    }

    if (cp < 0x80) {
        result += static_cast<char>(cp);
    } else if (cp < 0x800) {
        result += static_cast<char>(0xC0 | (cp >> 6));
        result += static_cast<char>(0x80 | (cp & 0x3F));
    } else if (cp < 0x10000) {
        result += static_cast<char>(0xE0 | (cp >> 12));
        result += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
        result += static_cast<char>(0x80 | (cp & 0x3F));
    } else {
        result += static_cast<char>(0xF0 | (cp >> 18));
        result += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
        result += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
        result += static_cast<char>(0x80 | (cp & 0x3F));
    }

    return result;
}
