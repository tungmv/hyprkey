# HyprKey: System Architecture

## High-Level Architecture

```
┌──────────────────────────────────────────────────────────────┐
│                        Wayland / X11 session                 │
│                                                              │
│   ┌────────────────────────────────────────────────────┐     │
│   │                    Fcitx5 daemon                   │     │
│   │  ┌──────────────────────────────────────────────┐  │     │
│   │  │  keyboard addon → focus / IM switching       │  │     │
│   │  ├──────────────────────────────────────────────┤  │     │
│   │  │  hyprkey addon (platforms/linux)             │  │     │
│   │  │   • Engine.cpp    – InputMethodEngineV2      │  │     │
│   │  │   • RustBridge.cpp – FFI wrapper, UTF-8      │  │     │
│   │  │   • KeycodeMap.h  – keysym → engine keycode  │  │     │
│   │  └───────────────────┬──────────────────────────┘  │     │
│   └──────────────────────┼─────────────────────────────┘     │
│                          │ extern "C"                        │
└──────────────────────────┼───────────────────────────────────┘
                           ↓
         ┌─────────────────────────────────────────────┐
         │   Rust core (platform-agnostic, zero deps)  │
         │   7-stage validation-first pipeline         │
         ├─────────────────────────────────────────────┤
         │  Input layer: Telex | VNI | Shortcuts       │
         ├─────────────────────────────────────────────┤
         │  1. Stroke (đ/Đ)                            │
         │  2. Tone marks (sắc/huyền/hỏi/ngã/nặng)     │
         │  3. Vowel marks (circumflex/horn/breve)     │
         │  4. Mark removal (revert)                   │
         │  5. W-vowel (Telex "w" → "ư")               │
         │  6. Normal letter                           │
         │  7. Shortcut expansion                      │
         ├─────────────────────────────────────────────┤
         │  Validation (before transform)              │
         │  1. Must have vowel                         │
         │  2. Valid initials only                     │
         │  3. All chars parsed                        │
         │  4. Spelling rules (c/k/g)                  │
         │  5. Valid finals only                       │
         ├─────────────────────────────────────────────┤
         │  Data: vowel table, keycodes, dictionaries  │
         ├─────────────────────────────────────────────┤
         │  Result: action / backspace / UTF-32 chars  │
         └─────────────────────────────────────────────┘
                           ↓
        Fcitx5 renders preedit or commits text to the app
```

## Why an Fcitx5 addon

The addon sits inside the input method framework instead of hooking the keyboard
globally. That gives HyprKey:

- **No accessibility permissions** — nothing to grant, nothing to re-grant
- **Wayland-native** — text goes through the input-method protocol, not synthetic
  key events
- **Coexistence** — other Fcitx5 input methods (Japanese, Korean, Chinese)
  keep working; HyprKey is just one entry in the group
- **Two commit strategies** for different clients (see below)

## Data Flow: keystroke to output

### Example: typing "as" → "á" (Telex)

```
Key 'a'
 ├─ Fcitx5 forwards the key to the hyprkey addon
 ├─ KeycodeMap: keysym 'a' → engine keycode A
 ├─ RustBridge::processKey() → ime_key_ext()
 ├─ Engine: append 'a', validate "a" (valid), no transform
 └─ Result::none()  → addon lets the key through

Key 's'
 ├─ KeycodeMap: keysym 's' → engine keycode S
 ├─ Engine: 's' is the sắc mark and "a" is a valid vowel
 │   ├─ validate "á" → valid
 │   ├─ transform → 'á'
 │   └─ Result::send(backspace = 1, chars = ['á'])
 ├─ addon: preedit/commit path writes 'á'
 └─ Result has flags.consume → 's' is not passed through

Visible output: "á" (one character)
```

### Commit strategies (`Engine.cpp`)

| Client capability | Path | What the user sees |
| ----------------- | ---- | ------------------ |
| Preedit support | `setClientPreedit` + underline | composing text previewed, then committed |
| No preedit support | `deleteSurroundingText(-n, n)` then `commitString` | text replaced in place, no underline |

`showText` picks the strategy per input context; `finishText` decides whether the
composed word is committed (space, punctuation) or dropped (Escape, backspace
across the boundary).

### State per input context

`HyprKeyState` is registered as an input-context property, so every focused
field keeps its own preedit buffer. Switching windows does not leak half-typed
syllables between apps.

## FFI interface

```c
typedef struct {
    uint32_t chars[256];   // UTF-32 output
    uint8_t  action;       // 0=None, 1=Send, 2=Restore
    uint8_t  backspace;    // chars to delete first
    uint8_t  count;        // valid chars in `chars`
    uint8_t  flags;        // bit 0: origin key consumed
} ImeResult;

void        ime_init(void);
ImeResult*  ime_key_ext(uint16_t key, bool caps, bool ctrl, bool shift);
ImeResult*  ime_key_with_char(uint16_t key, bool caps, bool ctrl, bool shift, uint32_t ch);
void        ime_method(uint8_t method);      // 0 = Telex, 1 = VNI
void        ime_enabled(bool enabled);
void        ime_clear(void);
void        ime_clear_all(void);
void        ime_free(ImeResult* r);
int64_t     ime_get_buffer(uint32_t* out, int64_t maxLen);  // current preedit
```

Options surfaced by the addon: `ime_modern`, `ime_english_auto_restore`,
`ime_auto_capitalize`, `ime_esc_restore`, `ime_free_tone`,
`ime_skip_w_shortcut`, `ime_bracket_shortcut`,
`ime_allow_foreign_consonants`, plus shortcut management
(`ime_add_shortcut`, `ime_remove_shortcut`, `ime_clear_shortcuts`).

### Ownership and layout

- The engine allocates the result; the caller must call `ime_free` exactly once.
- `RustBridge.h` `static_assert`s the `ImeResult` offsets and total size against
  the Rust `#[repr(C)] Result`, so a layout drift fails the build, not the user.
- The engine is a single global behind a mutex: the addon is single-threaded per
  key event, but this keeps the FFI safe if another frontend is added later.

## Action types

| Value | Name | Meaning | Addon response |
| ----- | ---- | ------- | -------------- |
| 0 | None | No transformation | pass the key through |
| 1 | Send | Replace text | delete `backspace` chars, write `chars` |
| 2 | Restore | Revert a previous transform | same as Send, different intent |

## Keycode mapping

`KeycodeMap.h` converts `xkbcommon` keysyms (`XKB_KEY_a`, `XKB_KEY_1`, …) into
the compact integer keycodes the engine expects. This is the only place where
platform key numbering reaches the core; the core stays year-independent of X11,
Wayland, or any future frontend.

Modifiers are passed separately:

- `caps` — Caps Lock (or Shift, for letters) → produce uppercase
- `shift` — needed by VNI so `Shift+2` types `@` instead of the huyền mark
- `ctrl` — Hyper/Super/Ctrl → bypass the engine and clear the buffer

## Input handling rules

| Case | Action | Backspace | Output | Telex | VNI |
| ---- | ------ | --------- | ------ | ----- | --- |
| Pass-through | None | 0 | — | plain letters, ctrl+key | plain letters, ctrl+key |
| Tone mark | Send | 1 | vowel+mark | `as` → `á` | `a1` → `á` |
| Vowel mark | Send | 1+ | vowel+mark | `aa` → `â`, `ow` → `ơ` | `a6` → `â`, `o7` → `ơ` |
| Stroke | Send | 1+ | đ | `dd` → `đ` | `d9` → `đ` |
| Compound ươ | Send | 2 | ươ | `uow` → `ươ` | `u7o7` → `ươ` |
| Tone reposition | Send | 2+ | repositioned | `hoaf` → `hoà` | `hoa2` → `hoà` |
| Revert on double key | Send | 1+ | literal | `ass` → `as` | `a11` → `a1` |
| Shortcut | Send | N | expansion | `vn ` → `Việt Nam ` | same |
| `w` as ư | Send | 0 | ư | `w` → `ư`, `nhw` → `như` | — |

## English auto-restore

Telex maps `s`, `f`, `r`, `x`, `j`, `w` to marks, so English words get mangled
(`text` → `têt`). On a word boundary (space, punctuation, Enter) the engine
checks the composed word against the English dictionary:

1. If the composed word is not a valid Vietnamese syllable, restore the literal
   keystrokes that produced it.
2. If it is valid Vietnamese but the raw keystrokes form a known English word,
   prefer the English word (`tesla`, `with`, `user`).
3. Words that are valid Vietnamese *and* not in the English list stay
   Vietnamese — `mix` stays `mĩ`. ESC restores them explicitly.

## Initialization sequence

```
Fcitx5 starts
 ├─ addon manager reads share/fcitx5/addon/hyprkey.conf
 ├─ loads lib/hyprkey.so (dlopen)
 ├─ HyprKeyEngineFactory → new HyprKeyEngine(instance)
 │   ├─ RustBridge::initialize()  → ime_init()
 │   ├─ applyConfig()             → method + options into the engine
 │   └─ register "hyprKeyState" input-context property
 └─ input method entry "hyprkey" appears in the group
```

`install.sh` makes each of those steps resolve in a user-local install:
`~/.local/lib/fcitx5/hyprkey.so`, `~/.local/share/fcitx5/addon/hyprkey.conf`,
and `FCITX_ADDON_DIRS` exported for the session (systemd drop-in for
`omarchy-fcitx5.service` and a `uwsm/env.d` fragment).

## Runtime flow

```
User presses a key
   ↓
Fcitx5 → hyprkey addon keyEvent()
   ├─ skip when the engine is disabled or Ctrl/Super is held
   ├─ KeycodeMap → engine keycode
   ├─ RustBridge.processKey() → ime_key_ext()
   ↓
Result
   ├─ action None  → event not consumed, app receives the key
   ├─ action Send  → update preedit or delete+commit
   └─ flags.consume → swallow the origin key
```

## Performance

| Step | Cost |
| ---- | ---- |
| Fcitx5 dispatch + keysym mapping | a few μs |
| Rust `ime_key_ext()` | ~100–200μs (validation dominates) |
| UTF-32 → UTF-8 conversion | <10μs |
| preedit update or commit | handled by the client |

Memory is dominated by Fcitx5 itself; the addon plus Rust core add a few MB
resident, with a fixed-size buffer per input context and no per-keystroke heap
allocation in the transform path.

## Testing hooks

- `HeadlessEngineTest.cpp` boots a real Fcitx5 `Instance`, loads the built
  addon, and drives it with a recording input context — the closest thing to a
  unit test for the Fcitx5 boundary.
- `e2e-wayland.sh` spawns a GTK4 window (`im-client.py`) and types into it with
  `wtype`, exercising the real Wayland input-method protocol.

---

**Last Updated**: 2025-12-14
**Architecture**: validation-first Rust core, Fcitx5 frontend
**Platforms**: Linux (Fcitx5, Wayland + X11)
