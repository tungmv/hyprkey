//! Engine keycodes exchanged over FFI.
//!
//! The Linux frontend maps xkbcommon keysyms onto these in
//! `platforms/linux/src/KeycodeMap.h`. Values are unchanged from the
//! original HyprKey engine so the C++ shell needs no changes.

// Letters
pub const A: u16 = 0;
pub const S: u16 = 1;
pub const D: u16 = 2;
pub const F: u16 = 3;
pub const H: u16 = 4;
pub const G: u16 = 5;
pub const Z: u16 = 6;
pub const X: u16 = 7;
pub const C: u16 = 8;
pub const V: u16 = 9;
pub const B: u16 = 11;
pub const Q: u16 = 12;
pub const W: u16 = 13;
pub const E: u16 = 14;
pub const R: u16 = 15;
pub const Y: u16 = 16;
pub const T: u16 = 17;
pub const O: u16 = 31;
pub const U: u16 = 32;
pub const I: u16 = 34;
pub const P: u16 = 35;
pub const L: u16 = 37;
pub const J: u16 = 38;
pub const K: u16 = 40;
pub const N: u16 = 45;
pub const M: u16 = 46;

// Numbers
pub const N1: u16 = 18;
pub const N2: u16 = 19;
pub const N3: u16 = 20;
pub const N4: u16 = 21;
pub const N5: u16 = 23;
pub const N6: u16 = 22;
pub const N7: u16 = 26;
pub const N8: u16 = 28;
pub const N9: u16 = 25;
pub const N0: u16 = 29;

// Special
pub const SPACE: u16 = 49;
pub const DELETE: u16 = 51;
pub const TAB: u16 = 48;
pub const RETURN: u16 = 36;
pub const ENTER: u16 = 76;
pub const ESC: u16 = 53;
pub const LEFT: u16 = 123;
pub const RIGHT: u16 = 124;
pub const DOWN: u16 = 125;
pub const UP: u16 = 126;

// Punctuation
pub const DOT: u16 = 47;
pub const COMMA: u16 = 43;
pub const SLASH: u16 = 44;
pub const SEMICOLON: u16 = 41;
pub const QUOTE: u16 = 39;
pub const LBRACKET: u16 = 33;
pub const RBRACKET: u16 = 30;
pub const BACKSLASH: u16 = 42;
pub const MINUS: u16 = 27;
pub const EQUAL: u16 = 24;
pub const BACKQUOTE: u16 = 50;

/// The Unicode character a key produces, given the case/shift state the
/// frontend derived from the keysym (see `KeycodeMap::isShiftedSymbol`).
pub fn key_to_char(key: u16, caps: bool, shift: bool) -> Option<char> {
    if shift {
        let shifted = match key {
            N1 => '!',
            N2 => '@',
            N3 => '#',
            N4 => '$',
            N5 => '%',
            N6 => '^',
            N7 => '&',
            N8 => '*',
            N9 => '(',
            N0 => ')',
            MINUS => '_',
            EQUAL => '+',
            SEMICOLON => ':',
            QUOTE => '"',
            COMMA => '<',
            DOT => '>',
            SLASH => '?',
            BACKSLASH => '|',
            LBRACKET => '{',
            RBRACKET => '}',
            BACKQUOTE => '~',
            _ => '\0',
        };
        if shifted != '\0' {
            return Some(shifted);
        }
    }
    let ch = match key {
        A => 'a',
        B => 'b',
        C => 'c',
        D => 'd',
        E => 'e',
        F => 'f',
        G => 'g',
        H => 'h',
        I => 'i',
        J => 'j',
        K => 'k',
        L => 'l',
        M => 'm',
        N => 'n',
        O => 'o',
        P => 'p',
        Q => 'q',
        R => 'r',
        S => 's',
        T => 't',
        U => 'u',
        V => 'v',
        W => 'w',
        X => 'x',
        Y => 'y',
        Z => 'z',
        N0 => '0',
        N1 => '1',
        N2 => '2',
        N3 => '3',
        N4 => '4',
        N5 => '5',
        N6 => '6',
        N7 => '7',
        N8 => '8',
        N9 => '9',
        COMMA => ',',
        DOT => '.',
        SLASH => '/',
        SEMICOLON => ';',
        QUOTE => '\'',
        LBRACKET => '[',
        RBRACKET => ']',
        BACKSLASH => '\\',
        MINUS => '-',
        EQUAL => '=',
        BACKQUOTE => '`',
        SPACE => ' ',
        _ => return None,
    };
    Some(if caps && ch.is_ascii_alphabetic() {
        ch.to_ascii_uppercase()
    } else {
        ch
    })
}
