# HyprKey: Project Overview & Product Development Requirements

## Project Vision

HyprKey is a **high-performance Vietnamese input method** for Linux, shipped as
an Fcitx5 addon on top of a platform-agnostic Rust engine. It enables fast,
accurate Vietnamese typing on both Wayland and X11 with no keyboard hooks, no
accessibility permissions, and no telemetry. The project demonstrates
production-grade system software design: a zero-dependency Rust core, a thin C++
frontend, and a validation-first transformation pipeline grounded in Vietnamese
phonology.

## Product Goals

1. **Performance**: sub-millisecond keystroke processing (~0.1–0.2ms in the core)
2. **Reliability**: validation-first architecture — phonology is checked *before*
   any transformation
3. **Frameworks, not hooks**: live inside Fcitx5 rather than injecting key events
4. **Low footprint**: small resident set, no per-keystroke heap allocation
5. **Privacy**: fully offline; nothing typed ever leaves the machine

## Target Users

- **Primary**: Vietnamese developers and knowledge workers on Linux desktops
  (Hyprland, GNOME, KDE) who type Vietnamese daily
- **Secondary**: bilingual users who mix Vietnamese, English, and code in the
  same buffer all day
- **Requirement**: a desktop running Fcitx5 (Wayland or X11)

## Core Functional Requirements

### Input Methods
- **Telex**: `aa`/`ee`/`oo` for â/ê/ô, `w` for ư/ơ/ă, `dd` for đ,
  `s f r x j` for sắc/huyền/hỏi/ngã/nặng
- **VNI**: `1–5` for tones, `6`/`7`/`8` for â/ơ/ă, `9` for đ
- **Shortcuts**: user-defined abbreviations with longest-match-first priority

### Keystroke Processing
1. Buffer management: keep per-input-context state for multi-keystroke transforms
2. Validation: check the syllable against Vietnamese phonology rules
3. Transformation: apply tone marks and vowel modifiers, with repositioning
4. Output: commit replacement text, or pass the key through untouched

### Platform Integration (Fcitx5)
- Addon registration (`inputmethod/hyprkey.conf`, `addon/hyprkey.conf`)
- Two commit strategies: preedit for capable clients, delete-surrounding +
  commit for the rest
- `Ctrl+Space` toggles Vietnamese input; other input methods keep working
- `hk` CLI for `on`/`off`/`toggle`/`telex`/`vni`/`status`/`update`/`uninstall`

## Non-Functional Requirements

### Performance
- Keystroke latency: well under 1ms end-to-end
- CPU usage: negligible while typing
- No heap allocation on the transform path; fixed-size buffer per context

### Reliability
- 300+ Rust tests, including 22k Vietnamese and 100k English word dictionaries
- Validation-first: reject invalid Vietnamese before transforming
- Graceful fallback: pass through on disable or invalid input
- Regressions from reported issues are kept as permanent test cases

### Compatibility
- Fcitx5 5.1.5+ on Wayland and X11
- Any Linux distribution that packages Fcitx5 (Ubuntu, Fedora, Arch tested in CI)
- Source builds on any architecture Rust and Fcitx5 support

### Security & Privacy
- No network access at runtime
- BSD-3-Clause license
- No accessibility permission, no privileged helper, no telemetry

## Architecture Overview

```
Keystroke
    ↓
Fcitx5 (keyboard addon → hyprkey addon)
    ↓
HyprKey addon (C++): keysym → engine keycode, per-context state
    ↓
Rust engine (`ime_key_ext`) — validation-first 7-stage pipeline
 ├─ Stage 1: Stroke detection (đ/Đ)
 ├─ Stage 2: Tone mark detection (sắc/huyền/hỏi/ngã/nặng)
 ├─ Stage 3: Vowel mark detection (circumflex/horn/breve)
 ├─ Stage 4: Mark removal (revert previous marks)
 ├─ Stage 5: W-vowel handling (Telex "w" → "ư")
 ├─ Stage 6: Normal letter processing
 └─ Stage 7: Shortcut expansion
    ↓
Validation (5 phonology rules) — applied before transform
 ├─ Rule 1: must have a vowel
 ├─ Rule 2: valid initials only
 ├─ Rule 3: every character parses
 ├─ Rule 4: spelling rules (c/k/g restrictions)
 └─ Rule 5: valid finals only
    ↓
Transform (diacritics, tone marks, repositioning)
    ↓
Result (action, backspace count, UTF-32 chars, consumed flag)
    ↓
Fcitx5 commits the text to the focused client
```

## Success Metrics

| Metric | Target | Current | Status |
|--------|--------|---------|--------|
| Keystroke latency | <1ms | <0.2ms in core | ✓ Exceeds |
| Vietnamese dictionary accuracy | 100% | 100% (Telex, VNI, variants) | ✓ Met |
| English preservation | ≥97% | ≥97% (auto-restore) | ✓ Met |
| Code quality | Zero warnings | `cargo clippy -D warnings`, `-Wall -Wextra -Wpedantic` | ✓ Met |
| Install idempotency | Re-runnable | Covered by `InstallerTest.sh` | ✓ Met |

## Roadmap

### Phase 1: Fcitx5 addon (current)
- Telex + VNI with modern tone placement
- English auto-restore on word boundary, ESC restore
- Auto-capitalisation, gõ tắt (shortcuts), free-tone option
- `hk` CLI, user-local idempotent installer
- Wayland end-to-end test

### Phase 2: Polish
- Settings UI inside `fcitx5-configtool` for every engine option
- Per-application profiles (e.g. force English in terminals/IDEs)
- Better diagnostics (`hk doctor`) for broken sessions

### Phase 3: Reach
- Package for AUR, Fedora COPR, Debian/Ubuntu
- Per-user dictionaries and shortcut sync (local files first)
- Additional frontends (IBus) behind the same Rust core

## Development Standards

### Code Organization
- **Core** (`core/src/`): Rust engine, pure logic, zero platform dependencies
- **Platform** (`platforms/linux/`): Fcitx5 addon, FFI bridge, installer, CLI
- **Scripts** (`scripts/`): installer entry point, dictionary tests, release notes
- **Docs** (`docs/`): architecture, algorithms, standards

### Quality Gates
- Format: `cargo fmt --check`
- Lint: `cargo clippy -- -D warnings`
- Tests: `make test`, `make test-linux`, `bash platforms/linux/tests/InstallerTest.sh`
- Build: Rust core + CMake addon on a clean checkout

### Commit Message Format
Follow [Conventional Commits](https://www.conventionalcommits.org/):

```
type(scope): subject

body

footer
```

Examples:
- `feat(engine): add shortcut expansion for common abbreviations`
- `fix(transform): correct diacritic placement for ư vowel`
- `docs(ffi): update RustBridge interface documentation`
- `test(validation): add edge cases for invalid syllables`

## Dependencies

### Rust
- Zero production dependencies (pure stdlib)
- Dev: `rstest` and `serial_test`

### C++ / Fcitx5
- Fcitx5Core, Fcitx5Config, Fcitx5Utils, Fcitx5Module
- xkbcommon (keysyms)
- GoogleTest (tests only)

### Runtime
- Fcitx5 daemon, plus the desktop's usual IM environment variables
  (`GTK_IM_MODULE`, `QT_IM_MODULE`, `XMODIFIERS`, `SDL_IM_MODULE`)

## Maintenance & Support

### Release Schedule
- Patch releases: bug fixes (as needed)
- Minor releases: new features
- Major releases: breaking changes to FFI or file layout

### Community
- GitHub Issues: bug reports and feature requests
- GitHub Discussions: questions and support
- Contributing: see [CONTRIBUTING.md](../CONTRIBUTING.md)

## Success Criteria for Milestones

**v1.0**
- Telex + VNI reliable across Chromium, Electron, GTK, Qt, and terminals
- Sub-millisecond engine, installer safe to re-run
- CI green on Rust tests, gtest, installer test, packaging

**v1.1+**
- Settings surfaced in `fcitx5-configtool`
- Per-application profiles
- Distribution packaging

---

**Last Updated**: 2025-12-14
**Status**: Active Development
**Platforms**: Linux (Fcitx5, Wayland + X11)
**Repository**: https://github.com/tungmv/hyprkey
