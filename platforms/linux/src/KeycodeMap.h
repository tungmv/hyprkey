#ifndef HYPRKEY_KEYCODE_MAP_H
#define HYPRKEY_KEYCODE_MAP_H

#include <cstdint>
#include <xkbcommon/xkbcommon-keysyms.h>

// Map X11/Wayland keysym to the engine keycode space
// Reference: core/src/data/keys.rs

namespace KeycodeMap {

// Engine keycodes (from core/src/data/keys.rs)
namespace EngineKey {
    constexpr uint16_t A = 0;
    constexpr uint16_t S = 1;
    constexpr uint16_t D = 2;
    constexpr uint16_t F = 3;
    constexpr uint16_t H = 4;
    constexpr uint16_t G = 5;
    constexpr uint16_t Z = 6;
    constexpr uint16_t X = 7;
    constexpr uint16_t C = 8;
    constexpr uint16_t V = 9;
    constexpr uint16_t B = 11;
    constexpr uint16_t Q = 12;
    constexpr uint16_t W = 13;
    constexpr uint16_t E = 14;
    constexpr uint16_t R = 15;
    constexpr uint16_t Y = 16;
    constexpr uint16_t T = 17;
    constexpr uint16_t N1 = 18;
    constexpr uint16_t N2 = 19;
    constexpr uint16_t N3 = 20;
    constexpr uint16_t N4 = 21;
    constexpr uint16_t N6 = 22;
    constexpr uint16_t N5 = 23;
    constexpr uint16_t EQUAL = 24;
    constexpr uint16_t N9 = 25;
    constexpr uint16_t N7 = 26;
    constexpr uint16_t MINUS = 27;
    constexpr uint16_t N8 = 28;
    constexpr uint16_t N0 = 29;
    constexpr uint16_t RBRACKET = 30;
    constexpr uint16_t O = 31;
    constexpr uint16_t U = 32;
    constexpr uint16_t LBRACKET = 33;
    constexpr uint16_t I = 34;
    constexpr uint16_t P = 35;
    constexpr uint16_t RETURN = 36;
    constexpr uint16_t L = 37;
    constexpr uint16_t J = 38;
    constexpr uint16_t QUOTE = 39;
    constexpr uint16_t K = 40;
    constexpr uint16_t SEMICOLON = 41;
    constexpr uint16_t BACKSLASH = 42;
    constexpr uint16_t COMMA = 43;
    constexpr uint16_t SLASH = 44;
    constexpr uint16_t N = 45;
    constexpr uint16_t M = 46;
    constexpr uint16_t DOT = 47;
    constexpr uint16_t TAB = 48;
    constexpr uint16_t SPACE = 49;
    constexpr uint16_t BACKQUOTE = 50;
    constexpr uint16_t DELETE = 51;
    constexpr uint16_t ESC = 53;
    constexpr uint16_t ENTER = 76;
    constexpr uint16_t LEFT = 123;
    constexpr uint16_t RIGHT = 124;
    constexpr uint16_t DOWN = 125;
    constexpr uint16_t UP = 126;

    // Invalid/unknown key
    constexpr uint16_t UNKNOWN = 0xFF;
}

// Convert XKB keysym to an engine keycode
inline uint16_t keysymToKeycode(uint32_t keysym) {
    // Handle both lowercase and uppercase letters
    switch (keysym) {
        // Letters (lowercase and uppercase)
        case XKB_KEY_a: case XKB_KEY_A: return EngineKey::A;
        case XKB_KEY_b: case XKB_KEY_B: return EngineKey::B;
        case XKB_KEY_c: case XKB_KEY_C: return EngineKey::C;
        case XKB_KEY_d: case XKB_KEY_D: return EngineKey::D;
        case XKB_KEY_e: case XKB_KEY_E: return EngineKey::E;
        case XKB_KEY_f: case XKB_KEY_F: return EngineKey::F;
        case XKB_KEY_g: case XKB_KEY_G: return EngineKey::G;
        case XKB_KEY_h: case XKB_KEY_H: return EngineKey::H;
        case XKB_KEY_i: case XKB_KEY_I: return EngineKey::I;
        case XKB_KEY_j: case XKB_KEY_J: return EngineKey::J;
        case XKB_KEY_k: case XKB_KEY_K: return EngineKey::K;
        case XKB_KEY_l: case XKB_KEY_L: return EngineKey::L;
        case XKB_KEY_m: case XKB_KEY_M: return EngineKey::M;
        case XKB_KEY_n: case XKB_KEY_N: return EngineKey::N;
        case XKB_KEY_o: case XKB_KEY_O: return EngineKey::O;
        case XKB_KEY_p: case XKB_KEY_P: return EngineKey::P;
        case XKB_KEY_q: case XKB_KEY_Q: return EngineKey::Q;
        case XKB_KEY_r: case XKB_KEY_R: return EngineKey::R;
        case XKB_KEY_s: case XKB_KEY_S: return EngineKey::S;
        case XKB_KEY_t: case XKB_KEY_T: return EngineKey::T;
        case XKB_KEY_u: case XKB_KEY_U: return EngineKey::U;
        case XKB_KEY_v: case XKB_KEY_V: return EngineKey::V;
        case XKB_KEY_w: case XKB_KEY_W: return EngineKey::W;
        case XKB_KEY_x: case XKB_KEY_X: return EngineKey::X;
        case XKB_KEY_y: case XKB_KEY_Y: return EngineKey::Y;
        case XKB_KEY_z: case XKB_KEY_Z: return EngineKey::Z;

        // Numbers
        case XKB_KEY_0: case XKB_KEY_parenright: return EngineKey::N0;
        case XKB_KEY_1: case XKB_KEY_exclam: return EngineKey::N1;
        case XKB_KEY_2: case XKB_KEY_at: return EngineKey::N2;
        case XKB_KEY_3: case XKB_KEY_numbersign: return EngineKey::N3;
        case XKB_KEY_4: case XKB_KEY_dollar: return EngineKey::N4;
        case XKB_KEY_5: case XKB_KEY_percent: return EngineKey::N5;
        case XKB_KEY_6: case XKB_KEY_asciicircum: return EngineKey::N6;
        case XKB_KEY_7: case XKB_KEY_ampersand: return EngineKey::N7;
        case XKB_KEY_8: case XKB_KEY_asterisk: return EngineKey::N8;
        case XKB_KEY_9: case XKB_KEY_parenleft: return EngineKey::N9;

        // Punctuation
        case XKB_KEY_space: return EngineKey::SPACE;
        case XKB_KEY_Return: return EngineKey::RETURN;
        case XKB_KEY_Tab: return EngineKey::TAB;
        case XKB_KEY_BackSpace: return EngineKey::DELETE;
        case XKB_KEY_Escape: return EngineKey::ESC;
        case XKB_KEY_comma: case XKB_KEY_less: return EngineKey::COMMA;
        case XKB_KEY_period: case XKB_KEY_greater: return EngineKey::DOT;
        case XKB_KEY_slash: case XKB_KEY_question: return EngineKey::SLASH;
        case XKB_KEY_semicolon: case XKB_KEY_colon: return EngineKey::SEMICOLON;
        case XKB_KEY_apostrophe: case XKB_KEY_quotedbl: return EngineKey::QUOTE;
        case XKB_KEY_bracketleft: case XKB_KEY_braceleft: return EngineKey::LBRACKET;
        case XKB_KEY_bracketright: case XKB_KEY_braceright: return EngineKey::RBRACKET;
        case XKB_KEY_backslash: case XKB_KEY_bar: return EngineKey::BACKSLASH;
        case XKB_KEY_minus: case XKB_KEY_underscore: return EngineKey::MINUS;
        case XKB_KEY_equal: case XKB_KEY_plus: return EngineKey::EQUAL;
        case XKB_KEY_grave: case XKB_KEY_asciitilde: return EngineKey::BACKQUOTE;

        // Arrow keys
        case XKB_KEY_Left: return EngineKey::LEFT;
        case XKB_KEY_Right: return EngineKey::RIGHT;
        case XKB_KEY_Up: return EngineKey::UP;
        case XKB_KEY_Down: return EngineKey::DOWN;

        default: return EngineKey::UNKNOWN;
    }
}

// Check if key is a word break (space, punctuation, arrows, etc.)
inline bool isBreakKey(uint32_t keysym) {
    switch (keysym) {
        case XKB_KEY_space:
        case XKB_KEY_Tab:
        case XKB_KEY_Return:
        case XKB_KEY_Escape:
        case XKB_KEY_Left:
        case XKB_KEY_Right:
        case XKB_KEY_Up:
        case XKB_KEY_Down:
        case XKB_KEY_exclam:
        case XKB_KEY_at:
        case XKB_KEY_numbersign:
        case XKB_KEY_dollar:
        case XKB_KEY_percent:
        case XKB_KEY_asciicircum:
        case XKB_KEY_ampersand:
        case XKB_KEY_asterisk:
        case XKB_KEY_parenleft:
        case XKB_KEY_parenright:
        case XKB_KEY_comma: case XKB_KEY_less:
        case XKB_KEY_period: case XKB_KEY_greater:
        case XKB_KEY_slash: case XKB_KEY_question:
        case XKB_KEY_semicolon: case XKB_KEY_colon:
        case XKB_KEY_apostrophe: case XKB_KEY_quotedbl:
        case XKB_KEY_bracketleft: case XKB_KEY_braceleft:
        case XKB_KEY_bracketright: case XKB_KEY_braceright:
        case XKB_KEY_backslash: case XKB_KEY_bar:
        case XKB_KEY_minus: case XKB_KEY_underscore:
        case XKB_KEY_equal: case XKB_KEY_plus:
        case XKB_KEY_grave: case XKB_KEY_asciitilde:
            return true;
        default:
            return false;
    }
}

// Check if the keysym is a shifted symbol (Shift+1 → !, Shift+, → <, …).
// Fcitx does not always report the Shift state next to the keysym, but the
// symbol itself is unambiguous, and the engine needs `shift` to tell break
// characters apart from their unshifted keys (for shortcut prefixes and
// backspace-after-break restore).
inline bool isShiftedSymbol(uint32_t keysym) {
    switch (keysym) {
        case XKB_KEY_exclam:
        case XKB_KEY_at:
        case XKB_KEY_numbersign:
        case XKB_KEY_dollar:
        case XKB_KEY_percent:
        case XKB_KEY_asciicircum:
        case XKB_KEY_ampersand:
        case XKB_KEY_asterisk:
        case XKB_KEY_parenleft:
        case XKB_KEY_parenright:
        case XKB_KEY_underscore:
        case XKB_KEY_plus:
        case XKB_KEY_colon:
        case XKB_KEY_quotedbl:
        case XKB_KEY_less:
        case XKB_KEY_greater:
        case XKB_KEY_question:
        case XKB_KEY_bar:
        case XKB_KEY_braceleft:
        case XKB_KEY_braceright:
        case XKB_KEY_asciitilde:
            return true;
        default:
            return false;
    }
}

// Check if key is a letter (for IME processing)
inline bool isLetterKey(uint32_t keysym) {
    return (keysym >= XKB_KEY_a && keysym <= XKB_KEY_z) ||
           (keysym >= XKB_KEY_A && keysym <= XKB_KEY_Z);
}

// Check if key is a number (for VNI mode)
inline bool isNumberKey(uint32_t keysym) {
    return (keysym >= XKB_KEY_0 && keysym <= XKB_KEY_9);
}

} // namespace KeycodeMap

#endif // HYPRKEY_KEYCODE_MAP_H
