# Contributing to HyprKey

Thank you for your interest in contributing! 🎉

HyprKey is a Vietnamese input method for Linux: a Rust core plus an Fcitx5
addon in `platforms/linux/`.

## Getting Started

1. Fork the repository
2. Clone your fork: `git clone https://github.com/<you>/hyprkey`
3. Install the build dependencies (see below)
4. Create a branch: `git checkout -b feature/my-feature`

## Build Dependencies

```bash
# Ubuntu/Debian
sudo apt install cmake pkg-config fcitx5 libfcitx5core-dev \
  libfcitx5config-dev libfcitx5utils-dev fcitx5-modules-dev \
  libxkbcommon-dev libgtest-dev

# Fedora
sudo dnf install cmake pkg-config fcitx5 fcitx5-devel \
  libxkbcommon-devel gtest-devel

# Arch
sudo pacman -S cmake pkg-config fcitx5 xkbcommon gtest
```

Plus a stable Rust toolchain.

## Development Workflow

### For the Rust core

```bash
cd core

cargo test          # run the suite
cargo fmt           # format
cargo clippy -- -D warnings
cargo build --release
```

### For the Fcitx5 addon

```bash
./platforms/linux/scripts/build.sh
./platforms/linux/scripts/test.sh

# install for your user, then log out/in
./platforms/linux/scripts/install.sh
hk on
```

The addon is a thin layer: keysym mapping, FFI calls, and text commit. If you
find yourself writing Vietnamese linguistics in C++, the logic belongs in
`core/` instead.

## Coding Standards

### Rust

- Follow [Rust API Guidelines](https://rust-lang.github.io/api-guidelines/)
- `cargo fmt` before committing
- No `cargo clippy` warnings
- Zero production dependencies in the core
- Add tests for new behaviour; reported regressions go in
  `core/tests/bug_reports_test.rs`

### C++

- C++20, `-Wall -Wextra -Wpedantic` clean
- No logic that belongs in the Rust core
- Keep the `ImeResult` layout assertions in `RustBridge.h` intact

### Shell

- `#!/usr/bin/env bash` with `set -euo pipefail`
- Installers must be idempotent and preserve configuration they did not create

## Commit Messages

Follow [Conventional Commits](https://www.conventionalcommits.org/):

```
feat: add VNI support for symbols
fix: keep tone placement for ươ syllables
docs: update installation guide
test: add engine regression cases
```

## Pull Requests

1. Update documentation if behaviour changes
2. Add tests for new features and bug fixes
3. Ensure all tests pass (`make test && make test-linux`)
4. Create a PR with a clear description

### PR Template

```markdown
## Description

Brief description of changes

## Type of Change

- [ ] Bug fix
- [ ] New feature
- [ ] Breaking change
- [ ] Documentation update

## Testing

How did you test this?

## Checklist

- [ ] Tests pass
- [ ] Documentation updated
```

## Code Review

- Be respectful and constructive
- Focus on code, not the person
- Suggest improvements, don't demand

## Questions?

Open an issue or discussion on GitHub!
