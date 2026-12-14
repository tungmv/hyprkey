# Development Guide

Complete guide for building, testing, and contributing to HyprKey on Linux.

## Prerequisites

| Tool     | Version | Install                                                    |
| -------- | ------- | ---------------------------------------------------------- |
| Rust     | 1.70+   | [rustup.rs](https://rustup.rs)                             |
| CMake    | 3.16+   | `sudo apt install cmake`                                   |
| Fcitx5   | 5.1.5+  | `sudo apt install fcitx5 libfcitx5core-dev libfcitx5config-dev libfcitx5utils-dev fcitx5-modules-dev` |
| xkbcommon| any     | `sudo apt install libxkbcommon-dev`                        |
| GTest    | any     | `sudo apt install libgtest-dev` (optional, for C++ tests)  |
| Git      | 2.30+   | Pre-installed                                              |

Fedora:

```bash
sudo dnf install cmake pkg-config fcitx5 fcitx5-devel libxkbcommon-devel gtest-devel
```

Arch:

```bash
sudo pacman -S cmake pkg-config fcitx5 xkbcommon gtest
```

## Quick Start

```bash
# Clone repository
git clone https://github.com/tungmv/hyprkey
cd hyprkey

# Run tests to verify setup
make test

# Build Rust core + Fcitx5 addon
make build

# Install for the current user
make install
```

## Project Layout

```
hyprkey/
├── core/                      # Rust engine (platform-agnostic)
│   ├── src/
│   │   ├── lib.rs             # FFI exports
│   │   ├── engine/            # Buffer, syllable, validation, transform, shortcut
│   │   ├── input/             # Telex + VNI
│   │   ├── data/              # Vowel tables, keycodes, dictionaries
│   │   └── updater/           # Version comparison helpers
│   ├── tests/                 # Integration tests + dictionaries
│   └── Cargo.toml
├── platforms/linux/           # Fcitx5 addon
│   ├── src/
│   │   ├── Engine.h/cpp       # InputMethodEngine implementation
│   │   ├── RustBridge.h/cpp   # C++ FFI wrapper
│   │   └── KeycodeMap.h       # X11/Wayland keysym → engine keycode
│   ├── data/                  # Fcitx5 addon + input method conf
│   ├── scripts/               # build / install / package / test / CLI
│   ├── tests/                 # gtest, installer, e2e Wayland
│   └── CMakeLists.txt
├── scripts/                   # dict tests, release notes, setup
├── docs/                      # This folder
└── Makefile
```

## Development Workflow

### 1. Initial Setup

```bash
git clone https://github.com/tungmv/hyprkey
cd hyprkey
make test        # Verify setup (runs cargo test)
make build       # Build core + addon
```

### 2. Making Changes

#### Rust Core Changes

```bash
# Edit core/src/*.rs files
vim core/src/engine/mod.rs

# Test changes
cargo test --manifest-path core/Cargo.toml

# Test a specific module
cargo test --manifest-path core/Cargo.toml engine::

# See test output
cargo test --manifest-path core/Cargo.toml -- --nocapture --test-threads=1
```

#### C++ Addon Changes

```bash
# Edit platforms/linux/src/*.cpp / *.h
vim platforms/linux/src/Engine.cpp

# Rebuild + run the addon tests
./platforms/linux/scripts/test.sh
```

The addon is a thin layer: it maps keysyms, calls the Rust engine over FFI,
and commits text through Fcitx5. Keep logic in the engine when possible.

### 3. Code Quality

```bash
# Format Rust code
make format

# Check for issues
make lint

# Full test pass
make test && make test-linux
```

## Building

### Rust core only

```bash
cargo build --manifest-path core/Cargo.toml --release

# Output
ls -la core/target/release/libhyprkey_core.so
```

### Fcitx5 addon

```bash
./platforms/linux/scripts/build.sh

# Output
ls -la platforms/linux/build/hyprkey.so
```

### Release tarball

```bash
make package

# Output
ls -la platforms/linux/hyprkey-linux.tar.gz
```

The package script verifies the `hyprkey-linux/` archive layout used by the
public installer and release workflows.

## Testing

| Layer | Command | Covers |
| ----- | ------- | ------ |
| Rust unit + integration | `make test` | Engine pipeline, dictionaries, regressions |
| Dictionaries | `make test-dict` | VN 100%, EN 97% thresholds |
| C++ unit (gtest) | `make test-linux` | Keycode map, FFI UTF-8 conversions |
| Headless engine | `ctest --test-dir platforms/linux/build -R headless` | Addon really loaded by Fcitx5 |
| Installer | `bash platforms/linux/tests/InstallerTest.sh` | Idempotent install/uninstall |
| End-to-end Wayland | `make test-e2e` | Real client, real preedit/commit |

The headless and e2e tests need a working Fcitx5 installation; everything else
runs anywhere.

## Debugging

### Rust core

```bash
RUST_LOG=debug cargo test --manifest-path core/Cargo.toml -- --nocapture
lldb -- cargo test --manifest-path core/Cargo.toml
```

### Fcitx5 addon

```bash
# Watch the addon log category
journalctl --user -u omarchy-fcitx5 -f

# Or run fcitx5 in the foreground
fcitx5 -d -r --replace 2>&1 | grep -i hyprkey
```

The addon logs under the `hyprkey` Fcitx5 log category
(`FCITX_LOG_RULES='fcitx5.hyprkey=5'` for debug).

### Common Debugging Tasks

**"Addon not listed in fcitx5-configtool"**

```bash
# Addon dir must be advertised to Fcitx5
echo "$FCITX_ADDON_DIRS"
ls ~/.local/share/fcitx5/addon/hyprkey.conf
ls ~/.local/lib/fcitx5/hyprkey.so
```

Re-run `./platforms/linux/scripts/install.sh` and log in again so the session
environment is reloaded.

**"Library not found" at runtime**

```bash
# Addon links against libhyprkey_core.so
ldd ~/.local/lib/fcitx5/hyprkey.so | grep hyprkey_core
```

Build the Rust core before the addon (`make build` does both).

**"Test failures after Rust update"**

```bash
make clean
make test
```

## Code Standards

### Rust

- **Formatting**: `cargo fmt` (enforced by CI)
- **Linting**: `cargo clippy -- -D warnings` (no warnings)
- **Testing**: All changes require passing test suite
- **Documentation**: Doc comments for public API
- **Zero dependencies** in the production core

### C++ (addon)

- **Standard**: C++20
- **Warnings**: `-Wall -Wextra -Wpedantic` must stay clean
- **Scope**: No Vietnamese linguistics logic — that belongs in `core/`
- **FFI**: Keep `ImeResult` layout assertions in `RustBridge.h` intact

### Commit Messages

Conventional commits:

```
feat: add tone repositioning for complex vowels
fix: prevent double tone marks on ươ syllables
docs: update architecture documentation
test: add edge cases for mark removal
refactor: simplify vowel detection logic
perf: optimize phonology algorithm
chore: update dependencies
```

## Troubleshooting

### Build Issues

| Problem                              | Solution                                            |
| ------------------------------------ | --------------------------------------------------- |
| `Fcitx5Core` not found by CMake      | Install `libfcitx5core-dev` / `fcitx5-devel`        |
| `xkbcommon-keysyms.h` missing        | Install `libxkbcommon-dev`                          |
| `GTest` not found                    | Install `libgtest-dev`, or configure with `-DBUILD_TESTS=OFF` |
| Rust library not found while building | Run `cargo build --release` in `core/` first       |

### Runtime Issues

| Problem                          | Solution                                                  |
| -------------------------------- | --------------------------------------------------------- |
| Addon not in Fcitx5 config tool  | Re-run install, then log out/in                           |
| Typing English, no Vietnamese    | `hk on`, or check `fcitx5-remote -n`                      |
| No Vietnamese in one app only    | Check the app's IM module (`GTK_IM_MODULE`/`QT_IM_MODULE`) |
| Text duplicated on fast typing   | Report with the app name and typing speed                 |

## Contributing

1. **Fork** the repository
2. **Create feature branch**: `git checkout -b feat/my-feature`
3. **Make changes** and add tests
4. **Run tests**: `make test && make test-linux`
5. **Format code**: `make format && make lint`
6. **Commit**: Follow conventional commits
7. **Push** to your fork
8. **Create Pull Request** with description

See [CONTRIBUTING.md](../CONTRIBUTING.md) for detailed guidelines.

## Release Process

Releases are automated via GitHub Actions:

```bash
# 1. Create git tag
git tag v1.2.3

# 2. Push to trigger CI/CD
git push origin v1.2.3

# 3. GitHub Actions automatically:
#    - Runs the Rust and addon test suites
#    - Builds and packages hyprkey-linux.tar.gz
#    - Smoke-tests the packaged installer
#    - Publishes the release
```

`make release`, `make release-minor` and `make release-major` automate the tag
and release-note steps.

## Useful Commands Reference

```bash
# Development
make test           # Rust tests
make test-linux     # Addon tests (gtest + installer)
make test-dict      # Dictionary thresholds
make test-e2e       # Wayland end-to-end
make format         # cargo fmt
make lint           # cargo clippy
make build          # Core + addon
make clean          # Clean artifacts

# Install
make run            # Build + install + restart Fcitx5 + activate (live session)
make install        # Build + install for current user
make uninstall      # Remove user-local install
make package        # Release tarball
```

## Related Documentation

- System Architecture: [`docs/system-architecture.md`](system-architecture.md)
- Core engine algorithm: [`docs/core-engine-algorithm.md`](core-engine-algorithm.md)
- Validation rules: [`docs/validation-algorithm.md`](validation-algorithm.md)
- Vietnamese language system: [`docs/vietnamese-language-system.md`](vietnamese-language-system.md)
- Common issues: [`docs/common-issues.md`](common-issues.md)
