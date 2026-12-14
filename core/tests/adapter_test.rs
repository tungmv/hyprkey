//! Adapter tests: drive the `ime_*` FFI exactly like the C++ shell does
//! (keycode + caps/shift, screen = preedit diff application) and check the
//! Funput engine's answers.
use hyprkey_core::keys::*;
use hyprkey_core::*;
use serial_test::serial;

struct Out {
    action: u8,
    backspace: usize,
    text: String,
    consumed: bool,
}

fn press(key: u16) -> Out {
    press_ext(key, false, false)
}

fn press_ext(key: u16, caps: bool, shift: bool) -> Out {
    let r = ime_key_ext(key, caps, false, shift);
    let r = unsafe { &*r };
    let out = Out {
        action: r.action,
        backspace: r.backspace as usize,
        consumed: r.flags & FLAG_KEY_CONSUMED != 0,
        text: (0..r.count as usize)
            .filter_map(|i| char::from_u32(r.chars[i]))
            .collect(),
    };
    unsafe { ime_free(r as *const _ as *mut Result) };
    out
}

fn dropped(s: &str, n: usize) -> String {
    s.chars()
        .take(s.chars().count().saturating_sub(n))
        .collect()
}

fn buffer() -> String {
    let mut buf = [0u32; 256];
    let n = unsafe { ime_get_buffer(buf.as_mut_ptr(), 256) };
    (0..n as usize)
        .filter_map(|i| char::from_u32(buf[i]))
        .collect()
}

/// Simulate the C++ shell: non-break keys update the preedit (send diff or
/// buffer), break keys commit the preedit and the client then types the
/// boundary char itself unless the result already consumed it.
fn screen(keys: &[u16]) -> String {
    let mut preedit = String::new();
    let mut committed = String::new();
    for &k in keys {
        let r = press(k);
        if is_break_key(k) {
            if r.action == 1 {
                preedit = dropped(&preedit, r.backspace) + &r.text;
            }
            committed.push_str(&preedit);
            preedit.clear();
            if r.action != 1 || !r.consumed {
                let c = break_char(k);
                if c != '\0' {
                    committed.push(c);
                }
            }
        } else if r.action == 1 {
            preedit = dropped(&preedit, r.backspace) + &r.text;
        } else {
            preedit = buffer();
        }
    }
    committed.push_str(&preedit);
    committed
}

fn is_break_key(k: u16) -> bool {
    matches!(
        k,
        SPACE
            | TAB
            | RETURN
            | ENTER
            | ESC
            | DOT
            | COMMA
            | SLASH
            | SEMICOLON
            | QUOTE
            | LBRACKET
            | RBRACKET
            | BACKSLASH
            | MINUS
            | EQUAL
            | BACKQUOTE
            | LEFT
            | RIGHT
            | UP
            | DOWN
    )
}

fn break_char(k: u16) -> char {
    match k {
        SPACE => ' ',
        DOT => '.',
        COMMA => ',',
        ESC => '\0', // client cancels its UI; no character is inserted
        _ => '?',
    }
}

fn reset() {
    ime_init();
    ime_method(0);
    ime_enabled(true);
    ime_english_auto_restore(false);
    ime_esc_restore(false);
    ime_modern(true);
    ime_auto_capitalize(false);
    ime_allow_foreign_consonants(false);
    ime_skip_w_shortcut(false);
    ime_bracket_shortcut(false);
    ime_free_tone(false);
    ime_clear_shortcuts();
}

#[test]
#[serial]
fn telex_tone_and_word() {
    reset();
    screen(&[A, S]);
    assert_eq!(buffer(), "á");
    ime_clear();
    assert_eq!(screen(&[V, I, E, T, J]), "việt");
}

#[test]
#[serial]
fn vni_tone() {
    reset();
    ime_method(1);
    assert_eq!(screen(&[A, N1]), "á");
    ime_clear();
    assert_eq!(screen(&[V, I, E, N6, T, N5]), "việt");
}

#[test]
#[serial]
fn english_restore_on_space() {
    reset();
    ime_english_auto_restore(true);
    assert_eq!(screen(&[T, E, X, T, SPACE]), "text ");
}

#[test]
#[serial]
fn esc_restore_full_sequence() {
    reset();
    ime_esc_restore(true);
    // One continuous sequence incl. ESC: the word flips back to raw keys
    // (the sim appends nothing for ESC itself, like a client cancel).
    assert_eq!(screen(&[U, S, E, R, ESC]), "user");
    assert_eq!(buffer(), "");
}

#[test]
#[serial]
fn backspace_syncs_buffer() {
    reset();
    assert_eq!(screen(&[V, I, E, T, J]), "việt");
    press(DELETE);
    assert_eq!(buffer(), "việ");
}

#[test]
#[serial]
fn bracket_shortcut_in_telex() {
    reset();
    ime_bracket_shortcut(true);
    let r = press(RBRACKET);
    assert_eq!(r.action, 1);
    assert_eq!(r.text, "ư");
    ime_clear();
    let r = press(LBRACKET);
    assert_eq!(r.text, "ơ");
}

#[test]
#[serial]
fn skip_w_keeps_lone_w() {
    reset();
    ime_skip_w_shortcut(true);
    press(W);
    assert_eq!(buffer(), "w");
}

#[test]
#[serial]
fn shortcut_expands_and_consumes_space() {
    reset();
    let trigger = std::ffi::CString::new("vn").unwrap();
    let replacement = std::ffi::CString::new("Việt Nam").unwrap();
    unsafe { ime_add_shortcut(trigger.as_ptr(), replacement.as_ptr()) };
    assert_eq!(screen(&[V, N, SPACE]), "Việt Nam ");
}

#[test]
#[serial]
fn modern_tone_placement() {
    reset();
    assert_eq!(screen(&[H, O, A, F]), "hoà");
    reset();
    ime_modern(false);
    assert_eq!(screen(&[H, O, A, F]), "hòa");
}

#[test]
#[serial]
fn get_buffer_ffi() {
    reset();
    press(A);
    assert_eq!(buffer(), "a");
    ime_clear();
    assert_eq!(buffer(), "");
}

#[test]
#[serial]
fn caps_letter_is_uppercase() {
    reset();
    let _ = press_ext(W, true, false);
    assert_eq!(buffer(), "W");
    ime_clear();
    let _ = press_ext(A, true, false);
    assert_eq!(buffer(), "A");
}
