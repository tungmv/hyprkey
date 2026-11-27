# HyprKey: Code Standards & Guidelines

## Rust Coding Standards

### Formatting & Linting
- **Formatter**: `cargo fmt` (automatic, enforced by CI)
- **Linter**: `cargo clippy -- -D warnings` (no warnings allowed)

### Code Style
- **Naming**: snake_case for functions/variables, CamelCase for types
- **Comments**: Inline comments for "why", not "what"
- **Documentation**: Public items require rustdoc comments (`///`)
- **Module Layout**:
  ```rust
  //! Module-level documentation

  // Imports
  use crate::module::Item;

  // Constants
  pub const MAX_BUFFER: usize = 64;

  // Type definitions
  pub struct MyStruct { }

  // Public functions
  pub fn my_function() { }

  // Private implementation
  fn private_helper() { }

  #[cfg(test)]
  mod tests { }
  ```

### Zero-Dependency Philosophy
- **Core** (`core/src/`): **no external dependencies** in production
- **Rationale**: the engine is loaded into every Fcitx5 process; it must stay
  small, auditable, and free of supply-chain risk
- **Allowed**: `rstest` and `serial_test` as dev-dependencies
- **Example**: character and dictionary tables are compiled in with
  `include_str!` / constants, not read at runtime

### API Guidelines
- **FFI Safety**: every `extern "C"` function is unsafe by contract
- **Memory**: results must be freed by the caller (`ime_free(ptr)`)
- **Error Handling**: return `null` or a default value, never panic across FFI
- **Layout**: `#[repr(C)]` structs must keep the `ImeResult` assertions in
  `platforms/linux/src/RustBridge.h` green

### Testing
- **Coverage**: every module keeps `#[cfg(test)] mod tests { }` where it makes
  sense, plus integration tests in `core/tests/`
- **Parametrization**: use `#[rstest]` for case tables
- **Naming**: `test_feature_case_expected` (e.g. `test_telex_a_s_returns_á`)
- **Run**: `make test`, or `cargo test --manifest-path core/Cargo.toml`

### Example
```rust
/// Convert Vietnamese vowel to uppercase.
///
/// # Arguments
/// * `ch` - Lowercase Vietnamese vowel (a-z)
///
/// # Returns
/// Uppercase equivalent using Unicode rules
pub fn to_uppercase(ch: char) -> char {
    ch.to_uppercase().next().unwrap_or(ch)
}

#[cfg(test)]
mod tests {
    use super::*;
    use rstest::rstest;

    #[rstest]
    #[case('á', 'Á')]
    #[case('ơ', 'Ơ')]
    #[case('a', 'A')]
    fn test_vietnamese_uppercase(#[case] input: char, #[case] expected: char) {
        assert_eq!(to_uppercase(input), expected);
    }
}
```

## C++ Coding Standards (Fcitx5 addon)

### Style Guide
- **Standard**: C++20 (Fcitx5 ≥ 5.1.5 headers need `std::span` / ranges)
- **Formatting**: 4 spaces, 100-column soft limit, braces on the same line
- **Warnings**: `-Wall -Wextra -Wpedantic` must stay clean
- **Naming**: `camelCase` for functions, `PascalCase` for types,
  `trailingUnderscore_` for members

### Scope Discipline
- **No Vietnamese linguistics in C++** — tones, vowels, validation and shortcuts
  belong in `core/`
- The addon only: maps keysyms, calls the FFI, manages per-input-context state,
  and commits text through Fcitx5
- Keep the FFI struct assertions in `RustBridge.h` intact

### File Organization
```cpp
#include "Engine.h"

#include <cstddef>
#include <string>

namespace HyprKey {
namespace {

/// Helper description.
int helper(const std::string& text) { /* ... */ }

} // namespace

void HyprKeyEngine::method() { /* ... */ }

} // namespace HyprKey
```

### Memory and Ownership
- Rust results are owned by Rust: convert to `std::string` and immediately
  `ime_free` the pointer (`RustBridge::processKey` does this)
- No manual `new`/`delete` for engine state; Fcitx5 factories own the objects

### Logging
- Use the `hyprkey` Fcitx5 log category: `HYPRKEY_DEBUG()`, `HYPRKEY_INFO()`,
  `HYPRKEY_WARN()`, `HYPRKEY_ERROR()`
- Log decisions that are hard to reproduce (commit strategy, buffer resets),
  not every keystroke at info level

## Shell Script Standards

- **Shebang**: `#!/usr/bin/env bash` (except `#!/bin/bash` where `pipefail`
  conventions already exist)
- **Strict mode**: `set -euo pipefail`
- **Idempotency**: `scripts/install.sh` must be safe to run repeatedly; never
  drop user configuration it did not create
- **Quoting**: quote every expansion; `shellcheck` should stay quiet
- **Messages**: Vietnamese for user-facing install output, English for logs

## Commit Message Format

Follow [Conventional Commits](https://www.conventionalcommits.org/).

```
<type>(<scope>): <subject>

<body>

<footer>
```

### Types
| Type | Purpose | Example |
|------|---------|---------|
| **feat** | New feature | `feat(engine): add shortcut table expansion` |
| **fix** | Bug fix | `fix(transform): correct ư placement in compound vowels` |
| **docs** | Documentation | `docs(ffi): clarify memory ownership in ime_free` |
| **style** | Formatting | `style(rust): apply cargo fmt to engine module` |
| **test** | Tests | `test(validation): add edge case for invalid syllables` |
| **chore** | Build/CI | `chore(ci): update GitHub Actions workflow` |
| **refactor** | Reorganization | `refactor(buffer): simplify last-vowel lookup` |

### Scope
- `engine`, `input`, `data`, `ffi`, `fcitx`, `cli`, `installer`, `ci`, `docs`

### Subject Line
- Imperative mood: "add", not "adds" or "added"
- Lowercase first letter, no trailing period
- Maximum 50 characters

### Body
- Explain what and why, not how
- Wrap at 72 characters
- Reference issues: "Closes #123"

## Documentation Standards

### Code Comments
- **Module-level**: `//!` with purpose and usage examples
- **Function-level**: `///` with Args, Returns, Safety (if applicable)
- **Inline**: `//` for non-obvious logic only

### Examples in Docs
```rust
/// Process keystroke and transform Vietnamese text.
///
/// # Arguments
/// * `key` - engine keycode (see `data/keys.rs`)
/// * `caps` - true if uppercase should be produced
///
/// # Returns
/// Pointer to Result struct with action, backspace count, output chars.
/// Caller must free with `ime_free()`.
///
/// # Example
/// ```c
/// ImeResult* r = ime_key_ext(keys::A, false, false, false);
/// if (r && r->action == 1) {
///     // delete r->backspace chars, then write r->chars
/// }
/// ime_free(r);
/// ```
#[no_mangle]
pub extern "C" fn ime_key_ext(key: u16, caps: bool, ctrl: bool, shift: bool) -> *mut Result { }
```

## Version Numbering

- **Semantic Versioning**: MAJOR.MINOR.PATCH
- **MAJOR**: breaking changes (rare)
- **MINOR**: new features, backward compatible
- **PATCH**: bug fixes only
- **Release**: tag with `v` prefix (`v1.2.3`); CI builds and publishes
  `hyprkey-linux.tar.gz`

## Pull Request Guidelines

- **Title**: follow commit message format
- **Description**: reference related issues
- **Changes**: one logical change per PR
- **Tests**: all behaviour changes come with tests; regressions go in
  `core/tests/bug_reports_test.rs`
- **CI**: must pass format, clippy, Rust tests, gtest, and the installer test
- **Review**: at least one approval before merge

---

**Last Updated**: 2025-12-14
**Enforced By**: GitHub Actions CI (`.github/workflows/ci.yml`)
