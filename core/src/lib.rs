//! HyprKey core: the Funput engine behind the original `ime_*` FFI.
//!
//! The Vietnamese composition engine is now Funput's (`funput-core` +
//! `funput-engine`, vendored under `vendor/`, MIT — see `vendor/LICENSE.funput`,
//! upstream https://github.com/Funput/Funput at 1059a10). The previous
//! hand-written HyprKey engine is gone.
//!
//! What remains here is only the translation layer the Linux Fcitx5 shell
//! already speaks: it hands over xkb-derived keycodes (`keys.rs`) plus
//! caps/shift/ctrl flags, and expects the old `#[repr(C)] Result`
//! (backspace count + UTF-32 chars + action). Funput's engine is
//! char-based, so each keystroke is translated keycode → char and fed to
//! `funput_engine::Engine::process_char`; its `ImeResult` is marshalled
//! back into the FFI struct. The C++ bridge (`RustBridge`) is unchanged.
//!
//! Option mapping (HyprKey config names → Funput `EngineConfig`):
//! - method 0/1 → Telex/VNI; Telex + bracket shortcuts → TelexAdvanced
//!   (Funput only composes `[`/`]` → ơ/ư there, which is what HyprKey's
//!   bracket shortcut did in plain Telex). Skip-W selects plain Telex
//!   (a lone `w` stays `w`, `ow`/`uw` still make ơ/ư) and wins over
//!   brackets when both are on — Funput has no separate skip-W knob in
//!   TelexAdvanced (its leading-`w` rule), and a bracket is punctuation
//!   again in plain Telex.
//! - english auto-restore → `smart_restore` (Funput also restores eagerly
//!   mid-word by default, as upstream ships it)
//! - free tone → `spell_check` inverted (Funput places a diacritic only
//!   when the result can still become a valid syllable)
//! - foreign consonants → `ExtraOnsets::ZFWJ` syllable rules
//! - modern tone → `ToneStyle`, auto-capitalize → `auto_capitalize`
//! - ESC restore → `Engine::flip_composing` (Vietnamese ⇄ raw keys),
//!   guarded so ESC on an already-raw word is a no-op like before
//!
//! Dropped with the old engine: immediate symbol shortcuts (`->` → `→`,
//! `√√` → `✅` — Funput gõ tắt only expands at word boundaries), shortcuts
//! firing on Enter, and backspace-after-space word-history restore
//! (Funput re-opens words via `adopt`, which the C++ shell does not call;
//! it cleared that state anyway).

pub mod keys;

use std::sync::Mutex;

use funput_core::{ExtraOnsets, InputMethod, SyllableRules, ToneStyle};
use funput_engine::{Action, Engine as FunputEngine, EngineConfig, ImeResult};

/// Capacity of `Result.chars`. Must match `kImeResultCapacity` in
/// `platforms/linux/src/RustBridge.h` (static-asserted there).
pub const MAX: usize = 256;

/// Engine action result. Layout is the FFI contract with RustBridge.h.
#[repr(C)]
pub struct Result {
    pub chars: [u32; MAX],
    pub action: u8,
    pub backspace: u8,
    pub count: u8,
    /// Bit 0: the boundary key already produced its character (it is the
    /// last char of `chars`), so the shell must not type it again.
    pub flags: u8,
}

#[repr(u8)]
#[derive(Clone, Copy, Debug, PartialEq)]
pub enum ImeAction {
    None = 0,
    Send = 1,
    Restore = 2,
}

/// Flag: key was consumed — its character is already in `chars`.
pub const FLAG_KEY_CONSUMED: u8 = 0x01;

impl Result {
    fn none() -> Self {
        Self {
            chars: [0; MAX],
            action: ImeAction::None as u8,
            backspace: 0,
            count: 0,
            flags: 0,
        }
    }

    fn from_funput(r: &ImeResult, consumed_key: bool) -> Self {
        let action = match r.action {
            Action::None => ImeAction::None,
            Action::Send => ImeAction::Send,
            Action::Restore => ImeAction::Restore,
        };
        if action == ImeAction::None {
            return Self::none();
        }
        let mut out = Self {
            chars: [0; MAX],
            action: action as u8,
            backspace: r.backspace.min(u8::MAX as usize) as u8,
            count: 0,
            flags: if consumed_key { FLAG_KEY_CONSUMED } else { 0 },
        };
        // count is u8: cap at 255 like the old engine did.
        let n = r.output.chars().count().min(u8::MAX as usize);
        for (i, c) in r.output.chars().take(n).enumerate() {
            out.chars[i] = c as u32;
        }
        out.count = n as u8;
        out
    }
}

/// Mirror of the HyprKey-facing toggles; rebuilt into an `EngineConfig`
/// on every setter. Defaults match the old engine's `Engine::new()`
/// (the C++ shell pushes its config on activation anyway).
#[derive(Clone)]
struct Opts {
    method: u8, // 0 = Telex, 1 = VNI
    enabled: bool,
    skip_w_shortcut: bool,
    bracket_shortcut: bool,
    esc_restore: bool,
    free_tone: bool,
    modern: bool,
    english_auto_restore: bool,
    auto_capitalize: bool,
    allow_foreign_consonants: bool,
}

impl Default for Opts {
    fn default() -> Self {
        Self {
            method: 0,
            enabled: true,
            skip_w_shortcut: false,
            bracket_shortcut: false,
            esc_restore: false,
            free_tone: false,
            modern: true,
            english_auto_restore: false,
            auto_capitalize: false,
            allow_foreign_consonants: false,
        }
    }
}

struct State {
    engine: FunputEngine,
    opts: Opts,
}

impl State {
    fn new() -> Self {
        let opts = Opts::default();
        let mut engine = FunputEngine::new();
        apply(&mut engine, &opts);
        Self { engine, opts }
    }

    fn configure(&mut self) {
        apply(&mut self.engine, &self.opts);
    }
}

fn apply(engine: &mut FunputEngine, o: &Opts) {
    let method = if o.method == 1 {
        InputMethod::Vni
    } else if o.bracket_shortcut && !o.skip_w_shortcut {
        InputMethod::TelexAdvanced
    } else {
        InputMethod::Telex
    };
    engine.configure(EngineConfig {
        method,
        tone_style: if o.modern {
            ToneStyle::Modern
        } else {
            ToneStyle::Traditional
        },
        smart_restore: o.english_auto_restore,
        spell_check: !o.free_tone,
        syllable_rules: if o.allow_foreign_consonants {
            SyllableRules::STANDARD.with_extra_onsets(ExtraOnsets::ZFWJ)
        } else {
            SyllableRules::STANDARD
        },
        auto_capitalize: o.auto_capitalize,
        ..EngineConfig::default()
    });
    engine.set_enabled(o.enabled);
}

static ENGINE: Mutex<Option<State>> = Mutex::new(None);

/// Run `f` against the state if initialized, else return `default`.
fn with_state_or<R>(default: R, f: impl FnOnce(&mut State) -> R) -> R {
    let mut guard = ENGINE.lock().unwrap_or_else(|e| e.into_inner());
    match guard.as_mut() {
        Some(s) => f(s),
        None => default,
    }
}

fn process(
    s: &mut State,
    key: u16,
    caps: bool,
    ctrl: bool,
    shift: bool,
    ch_override: Option<char>,
) -> Result {
    if ctrl && ch_override.is_none() {
        s.engine.clear();
        return Result::none();
    }

    match key {
        keys::DELETE => {
            let r = s.engine.on_backspace();
            return Result::from_funput(&r, false);
        }
        keys::ESC => {
            // Only flip when the shown word differs from the raw keys,
            // mirroring the old restore-to-raw (a second ESC did nothing).
            if s.opts.esc_restore
                && !s.engine.buffer().is_empty()
                && s.engine.buffer() != s.engine.keys()
            {
                let r = s.engine.flip_composing();
                s.engine.clear();
                return Result::from_funput(&r, false);
            }
            s.engine.clear();
            return Result::none();
        }
        // Keys with no character: finish the word and pass through.
        // The shell commits its preedit, then lets the client have the key.
        keys::TAB
        | keys::RETURN
        | keys::ENTER
        | keys::LEFT
        | keys::RIGHT
        | keys::UP
        | keys::DOWN => {
            s.engine.clear();
            return Result::none();
        }
        _ => {}
    }

    let Some(c) = ch_override.or_else(|| keys::key_to_char(key, caps, shift)) else {
        return Result::none();
    };
    let r = s.engine.process_char(c);
    // Funput's boundary results already append the boundary key
    // (restore/shortcut output ends with it); tell the shell so it does
    // not type the space/punctuation a second time. Composition results
    // (e.g. `]` → ư) never end with the key the user pressed as a
    // boundary — process_char only appends it on the boundary path.
    let is_boundary = c.is_whitespace() || c.is_ascii_punctuation();
    let consumed = is_boundary && r.action == Action::Send && r.output.ends_with(c);
    Result::from_funput(&r, consumed)
}

fn boxed(r: Result) -> *mut Result {
    Box::into_raw(Box::new(r))
}

// ============================================================
// FFI interface (unchanged surface — see RustBridge.h)
// ============================================================

/// Initialize the engine. Must be called once before other `ime_*` calls.
#[no_mangle]
pub extern "C" fn ime_init() {
    let mut guard = ENGINE.lock().unwrap_or_else(|e| e.into_inner());
    *guard = Some(State::new());
}

/// Process a key event (no shift). Returns a result to free with `ime_free`,
/// or null if the engine is not initialized.
#[no_mangle]
pub extern "C" fn ime_key(key: u16, caps: bool, ctrl: bool) -> *mut Result {
    ime_key_ext(key, caps, ctrl, false)
}

/// Process a key event with shift state (shifted symbols, VNI digits).
#[no_mangle]
pub extern "C" fn ime_key_ext(key: u16, caps: bool, ctrl: bool, shift: bool) -> *mut Result {
    with_state_or(std::ptr::null_mut(), |s| {
        boxed(process(s, key, caps, ctrl, shift, None))
    })
}

/// Process a key event carrying its actual Unicode character (used instead
/// of the keycode-derived char for shortcut matching).
#[no_mangle]
pub extern "C" fn ime_key_with_char(
    key: u16,
    caps: bool,
    ctrl: bool,
    shift: bool,
    char_code: u32,
) -> *mut Result {
    let ch = if char_code > 0 {
        char::from_u32(char_code)
    } else {
        None
    };
    with_state_or(std::ptr::null_mut(), |s| {
        boxed(process(s, key, caps, ctrl, shift, ch))
    })
}

/// Set input method: 0 = Telex, 1 = VNI.
#[no_mangle]
pub extern "C" fn ime_method(method: u8) {
    with_state_or((), |s| {
        s.opts.method = method;
        s.configure();
    });
}

/// Enable/disable Vietnamese composition (gõ tắt may still expand when
/// disabled, as before — Funput tracks raw keys for that).
#[no_mangle]
pub extern "C" fn ime_enabled(enabled: bool) {
    with_state_or((), |s| {
        s.opts.enabled = enabled;
        s.engine.set_enabled(enabled);
    });
}

/// Skip the lone-`w` → ư shortcut (selects plain Telex; see module docs).
#[no_mangle]
pub extern "C" fn ime_skip_w_shortcut(skip: bool) {
    with_state_or((), |s| {
        s.opts.skip_w_shortcut = skip;
        s.configure();
    });
}

/// `]` types ư and `[` types ơ (Funput TelexAdvanced).
#[no_mangle]
pub extern "C" fn ime_bracket_shortcut(enabled: bool) {
    with_state_or((), |s| {
        s.opts.bracket_shortcut = enabled;
        s.configure();
    });
}

/// ESC restores the raw keystrokes (Funput flip).
#[no_mangle]
pub extern "C" fn ime_esc_restore(enabled: bool) {
    with_state_or((), |s| {
        s.opts.esc_restore = enabled;
    });
}

/// Place diacritics without validity checks (inverted Funput spell-check).
#[no_mangle]
pub extern "C" fn ime_free_tone(enabled: bool) {
    with_state_or((), |s| {
        s.opts.free_tone = enabled;
        s.configure();
    });
}

/// Modern (`hoà`) vs traditional (`hòa`) tone placement.
#[no_mangle]
pub extern "C" fn ime_modern(modern: bool) {
    with_state_or((), |s| {
        s.opts.modern = modern;
        s.configure();
    });
}

/// Restore mis-rendered English words at a word boundary (and eagerly).
#[no_mangle]
pub extern "C" fn ime_english_auto_restore(enabled: bool) {
    with_state_or((), |s| {
        s.opts.english_auto_restore = enabled;
        s.configure();
    });
}

/// Capitalize the first letter after sentence-ending punctuation.
#[no_mangle]
pub extern "C" fn ime_auto_capitalize(enabled: bool) {
    with_state_or((), |s| {
        s.opts.auto_capitalize = enabled;
        s.configure();
    });
}

/// Accept z/w/j/f as Vietnamese initial consonants.
#[no_mangle]
pub extern "C" fn ime_allow_foreign_consonants(enabled: bool) {
    with_state_or((), |s| {
        s.opts.allow_foreign_consonants = enabled;
        s.configure();
    });
}

/// Clear the composing word (punctuation/word boundaries already do this
/// inside the engine; the shell calls it on focus/caret changes).
#[no_mangle]
pub extern "C" fn ime_clear() {
    with_state_or((), |s| s.engine.clear());
}

/// Clear everything, including correction/shortcut-undo state.
#[no_mangle]
pub extern "C" fn ime_clear_all() {
    with_state_or((), |s| s.engine.clear());
}

/// Copy the composed buffer as UTF-32 codepoints; returns chars written.
///
/// # Safety
/// `out` must point to at least `max_len * sizeof(u32)` valid bytes.
#[no_mangle]
pub unsafe extern "C" fn ime_get_buffer(out: *mut u32, max_len: i64) -> i64 {
    if out.is_null() || max_len <= 0 {
        return 0;
    }
    with_state_or(0, |s| {
        let buf: Vec<u32> = s.engine.buffer().chars().map(|c| c as u32).collect();
        let len = buf.len().min(max_len as usize);
        std::ptr::copy_nonoverlapping(buf.as_ptr(), out, len);
        len as i64
    })
}

/// Free a result from `ime_key*`.
///
/// # Safety
/// `r` must come from `ime_key*` (or be null) and be freed exactly once.
#[no_mangle]
pub unsafe extern "C" fn ime_free(r: *mut Result) {
    if !r.is_null() {
        drop(Box::from_raw(r));
    }
}

/// Add a gõ tắt shortcut (word-boundary expansion, smart-case like before).
///
/// # Safety
/// Both pointers must be valid null-terminated UTF-8 strings.
#[no_mangle]
pub unsafe extern "C" fn ime_add_shortcut(
    trigger: *const std::os::raw::c_char,
    replacement: *const std::os::raw::c_char,
) {
    if trigger.is_null() || replacement.is_null() {
        return;
    }
    let (Ok(trigger), Ok(replacement)) = (
        std::ffi::CStr::from_ptr(trigger).to_str(),
        std::ffi::CStr::from_ptr(replacement).to_str(),
    ) else {
        return;
    };
    with_state_or((), |s| {
        s.engine
            .add_shortcut(trigger.to_string(), replacement.to_string());
    });
}

/// Remove a shortcut.
///
/// # Safety
/// `trigger` must be a valid null-terminated UTF-8 string.
#[no_mangle]
pub unsafe extern "C" fn ime_remove_shortcut(trigger: *const std::os::raw::c_char) {
    if trigger.is_null() {
        return;
    }
    let Ok(trigger) = std::ffi::CStr::from_ptr(trigger).to_str() else {
        return;
    };
    with_state_or((), |s| s.engine.remove_shortcut(trigger));
}

/// Clear all shortcuts.
#[no_mangle]
pub extern "C" fn ime_clear_shortcuts() {
    with_state_or((), |s| s.engine.clear_shortcuts());
}

/// Re-open an already-committed word as the live composition (Funput adopt).
///
/// # Safety
/// `word` must be a valid null-terminated UTF-8 string.
#[no_mangle]
pub unsafe extern "C" fn ime_restore_word(word: *const std::os::raw::c_char) {
    if word.is_null() {
        return;
    }
    let Ok(word) = std::ffi::CStr::from_ptr(word).to_str() else {
        return;
    };
    with_state_or((), |s| {
        s.engine.adopt(word);
    });
}
