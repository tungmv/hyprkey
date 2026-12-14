# HyprKey: Codebase Summary

Directory structure, module responsibilities, and development entry points for the
HyprKey Vietnamese input method on Linux.

## Directory Structure

```
hyprkey/
├── core/                          # Rust engine (100% platform-agnostic)
│   ├── src/
│   │   ├── lib.rs                 # FFI exports (ime_init, ime_key_ext, ...)
│   │   ├── utils.rs               # Character/keycode helpers
│   │   │
│   │   ├── engine/                # Processing pipeline
│   │   │   ├── mod.rs             # Engine struct + key orchestration
│   │   │   ├── buffer.rs          # Typing buffer (MAX chars)
│   │   │   ├── syllable.rs        # Syllable parsing (C+G+V+C)
│   │   │   ├── validation.rs      # Vietnamese phonology rules (5 rules)
│   │   │   ├── transform.rs       # Diacritics + tone application
│   │   │   └── shortcut.rs        # User abbreviations with priority
│   │   │
│   │   ├── input/                 # Input method strategies
│   │   │   ├── mod.rs             # Method registry
│   │   │   ├── telex.rs           # Telex (aa/ee/oo, s/f/r/x/j, w, dd)
│   │   │   └── vni.rs             # VNI (1-5 marks, 6-8 vowels, 9 = đ)
│   │   │
│   │   ├── data/                  # Static Vietnamese linguistic data
│   │   │   ├── keys.rs            # Keycode constants
│   │   │   ├── chars.rs           # UTF-32 character helpers
│   │   │   ├── vowel.rs           # Vowel table
│   │   │   ├── constants.rs       # Consonants, valid clusters
│   │   │   ├── dictionary.rs      # Word lookup
│   │   │   ├── english_dict.rs    # English auto-restore word list
│   │   │   ├── telex_doubles.rs   # Double-key escape table
│   │   │   └── dictionaries/      # vi.dic, keep.dic
│   │   │
│   │   └── updater/               # Version comparison helpers (no HTTP)
│   │
│   ├── tests/                     # Integration tests + dictionaries
│   │   ├── common/mod.rs          # Test helpers (telex(), vni(), type_word)
│   │   ├── data/                  # 22k VN, 100k EN word lists
│   │   ├── vietnamese_dict_test.rs
│   │   ├── english_100k_test.rs
│   │   ├── bug_reports_test.rs    # Regression cases from reported issues
│   │   └── paragraph_test.rs      # Multi-word typing
│   │
│   └── Cargo.toml                 # Zero production dependencies
│
├── platforms/linux/               # Fcitx5 addon (the only platform layer)
│   ├── src/
│   │   ├── Engine.h/cpp           # InputMethodEngine implementation
│   │   ├── RustBridge.h/cpp       # C++ FFI wrapper (UTF-32 → UTF-8)
│   │   └── KeycodeMap.h           # xkb keysym → engine keycode
│   ├── data/
│   │   ├── hyprkey-addon.conf     # Fcitx5 addon registration
│   │   └── hyprkey.conf           # Input method entry
│   ├── scripts/
│   │   ├── build.sh               # Rust core + CMake build
│   │   ├── test.sh                # gtest + RustBridge tests
│   │   ├── install.sh             # Idempotent user-local installer
│   │   ├── hyprkey-cli.sh         # `hk` command (installed as `hk`)
│   │   └── package.sh             # Release tarball
│   ├── tests/
│   │   ├── KeycodeMapTest.cpp
│   │   ├── RustBridgeTest.cpp
│   │   ├── HeadlessEngineTest.cpp # Real Fcitx5 instance loads the addon
│   │   ├── InstallerTest.sh
│   │   ├── e2e-wayland.sh         # Types into a real Wayland client
│   │   └── im-client.py           # GTK4 client used by the e2e test
│   └── CMakeLists.txt
│
├── scripts/                       # Repo-level automation
│   ├── setup/linux.sh             # Public one-line installer
│   ├── test/dict.sh               # Dictionary thresholds summary
│   └── release/notes.sh           # Release notes from commits
│
├── docs/                          # Documentation (this folder)
├── Makefile                       # Dev/install/release targets
└── .github/workflows/             # ci.yml, pre-release.yml, release.yml
```

## Core Module Responsibilities

### `engine/mod.rs` — main pipeline
Orchestrates keystroke processing: stroke (đ), tone marks, vowel marks, mark
removal, Telex `w` handling, normal letters, shortcut expansion. Holds the
English auto-restore logic and word history that decides when an English word
should be restored on space.

### `engine/buffer.rs`
Fixed-capacity typing buffer with per-character tone/mark/stroke tracking.
Implements tone repositioning (`hoaf` → `hoà`).

### `engine/syllable.rs`
Parses the buffer into `(C₁)(G)V(C₂)`: initial consonant, glide, vowel, final.

### `engine/validation.rs`
Five validation-first rules applied **before** any transformation:
1. Must contain a vowel
2. Valid initials only
3. Every character must parse into the syllable pattern
4. Spelling rules (`c`/`k`/`g` restrictions)
5. Valid finals only (`c, ch, m, n, ng, nh, p, t`)

### `engine/transform.rs`
Applies tones and vowel marks with pattern handling (e.g. `uo` + horn →
`ươ`), mark removal on double keys, and tone repositioning.

### `engine/shortcut.rs`
Longest-match-first abbreviation expansion (`vn` → `Việt Nam`), with escaping
rules for literal input.

### `input/telex.rs`, `input/vni.rs`
Key tables for the two input methods. The engine is method-agnostic; these map
keys to tone/vowel/stroke actions.

### `data/`
Static tables only — no files are read at runtime except the compiled-in
dictionaries (`include_str!`). The core has zero production dependencies.

## Platform Layer (platforms/linux)

### `src/Engine.h/cpp`
Implements `fcitx::InputMethodEngineV2`. Two commit strategies:
- clients with preedit support get a plain (not underlined) preview
- clients without it get `deleteSurroundingText` + `commitString`

### `src/RustBridge.h/cpp`
Wraps the Rust FFI, converts the UTF-32 result to UTF-8, and asserts the
`ImeResult` layout matches `#[repr(C)] Result` in Rust.

### `src/KeycodeMap.h`
Maps `xkbcommon` keysyms to the integer keycodes the engine expects. This is
the only place where the platform's key numbering leaks into the core.

### `data/*.conf`
Fcitx5 addon metadata (`hyprkey-addon.conf`) and the input method entry
(`hyprkey.conf`, shown as “HyprKey”, label `VN`).

### `scripts/*`
- `build.sh` — builds `libhyprkey_core.so` then the addon
- `install.sh` — idempotent user-local install, keeps other Fcitx methods,
  sets `Ctrl+Space`, writes `~/.profile` globals and the addon dir env
- `hyprkey-cli.sh` — the `hk` command (`on/off/toggle/telex/vni/status/update`)
- `package.sh` — `hyprkey-linux.tar.gz` with layout verification

## FFI Contract

```rust
#[repr(C)]
pub struct Result {
    pub chars: [u32; 256],   // UTF-32 output
    pub action: u8,          // 0=None, 1=Send, 2=Restore
    pub backspace: u8,       // characters to delete
    pub count: u8,           // valid output chars
    pub flags: u8,
}
```

Exported functions: `ime_init`, `ime_key_ext`, `ime_key_with_char`,
`ime_method`, `ime_enabled`, `ime_clear`, `ime_clear_all`, `ime_get_buffer`,
`ime_free`, `ime_modern`, `ime_english_auto_restore`, `ime_auto_capitalize`,
`ime_esc_restore`, `ime_free_tone`, `ime_skip_w_shortcut`,
`ime_bracket_shortcut`, `ime_allow_foreign_consonants`, and the shortcut
functions (`ime_add_shortcut`, `ime_remove_shortcut`, `ime_clear_shortcuts`).

The engine is a single global guarded by a mutex; callers must free every
returned pointer with `ime_free`.

## Test Coverage

| Suite | Location | Scope |
| ----- | -------- | ----- |
| Dictionary | `core/tests/vietnamese_dict_test.rs` | 22k VN words, Telex/VNI + auto-restore |
| English | `core/tests/english_100k_test.rs` | 100k EN words, ≥97% preserved |
| Regressions | `core/tests/bug_reports_test.rs` | Reported issues, kept as test cases |
| Paragraphs | `core/tests/paragraph_test.rs` | Realistic multi-sentence typing |
| Options | `*_toggle_test.rs`, `auto_capitalize_test.rs` | Feature switches |
| Keycode map | `platforms/linux/tests/KeycodeMapTest.cpp` | keysym → keycode |
| FFI | `platforms/linux/tests/RustBridgeTest.cpp` | UTF-32 → UTF-8, layout |
| Headless engine | `platforms/linux/tests/HeadlessEngineTest.cpp` | Real Fcitx5 instance |
| Installer | `platforms/linux/tests/InstallerTest.sh` | Idempotency, profile edits |
| End-to-end | `platforms/linux/tests/e2e-wayland.sh` | Real Wayland client |

## Entry Points for Common Tasks

**Fix a transform bug** — reproduce in `core/tests/bug_reports_test.rs`, then
fix `core/src/engine/transform.rs` (and check `data/vowel.rs`).

**Add an option** — add the setter in `core/src/lib.rs`, store it in
`Engine`, surface it in `Engine.h/cpp`, then wire the CLI or config.

**Add a shortcut behaviour** — `core/src/engine/shortcut.rs`; keep
`shortcut_test`-style coverage in `core/tests/`.

**Change commit strategy** — `platforms/linux/src/Engine.cpp`
(`showText` / `finishText`); verify with `e2e-wayland.sh`.

**Add a keycode** — `platforms/linux/src/KeycodeMap.h` +
`platforms/linux/tests/KeycodeMapTest.cpp`.

## Performance

Per keystroke: lock (1–2μs) → validate (100–150μs) → transform (50–100μs) →
build result (20–30μs) → unlock. Comfortably under the 1ms budget; memory is a
few MB resident for `fcitx5` plus the addon.

---

**Last Updated**: 2025-12-14
**Platforms**: Linux (Fcitx5)
