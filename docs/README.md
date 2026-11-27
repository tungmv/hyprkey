# HyprKey Documentation

Welcome to the HyprKey documentation. HyprKey is a Vietnamese input method for
Linux, shipped as an Fcitx5 addon backed by a platform-agnostic Rust engine.

## Quick Navigation

### New to the project?

1. **[Project Overview & PDR](./project-overview-pdr.md)** (10 min)
   - Vision, goals, requirements
   - Target users and success metrics
   - Roadmap and development standards

2. **[Codebase Summary](./codebase-summary.md)** (15 min)
   - Directory structure
   - Module responsibilities
   - Entry points for common tasks

### Ready to contribute?

3. **[Development Guide](./development.md)** (15 min)
   - Prerequisites, build, test, debug
   - Release process

4. **[Code Standards](./code-standards.md)** (10 min)
   - Rust, C++ and shell conventions
   - FFI safety rules
   - Commit and PR guidelines

5. **[System Architecture](./system-architecture.md)** (20 min)
   - Fcitx5 integration
   - Keystroke-to-output data flow
   - FFI contract and commit strategies

### Understanding the algorithm

- **[Core Engine Algorithm](./core-engine-algorithm.md)** — the 7-stage pipeline
- **[Validation Algorithm](./validation-algorithm.md)** — the 5 phonology rules
- **[Vietnamese Language System](./vietnamese-language-system.md)** — linguistic background

## Documentation Map

```
project-overview-pdr.md     vision, requirements, roadmap
codebase-summary.md         structure, modules, entry points
development.md              build, test, debug, release
code-standards.md           Rust / C++ / shell conventions, FFI rules
system-architecture.md      Fcitx5 frontend, FFI, data flow
core-engine-algorithm.md    transformation pipeline in detail
validation-algorithm.md     syllable validation rules
vietnamese-language-system.md  orthography and typing methods
install-linux.md            installation and the `hk` CLI
common-issues.md            troubleshooting
```

## Common tasks

| I want to… | Read |
| ---------- | ---- |
| Install HyprKey | [install-linux.md](install-linux.md) |
| Understand why `text` becomes `têt` | [core-engine-algorithm.md](core-engine-algorithm.md) |
| Fix a validation edge case | [validation-algorithm.md](validation-algorithm.md) |
| Change how text is committed | [system-architecture.md](system-architecture.md) |
| Add a config option | [codebase-summary.md](codebase-summary.md#entry-points-for-common-tasks) |
| Fix a user-reported bug | [development.md](development.md#testing) + `core/tests/bug_reports_test.rs` |
| Troubleshoot a desktop | [common-issues.md](common-issues.md) |

## Key concepts

### Layers
1. **Fcitx5** — owns focus, input method switching, and text delivery
2. **Addon** (`platforms/linux`) — keysym mapping, per-context state, commit
3. **Engine** (`core`) — buffer → validation → transform → result
4. **Data** — vowel table, keycodes, compiled-in dictionaries

### Technologies
- **Rust** — core engine, zero production dependencies
- **C++20** — Fcitx5 frontend (thin: no linguistics logic)
- **Fcitx5** — input method framework, Wayland and X11
- **xkbcommon** — keysym definitions

### Quality targets
- Keystroke processing: <1ms (core is ~0.1–0.2ms)
- Vietnamese dictionary: 100% across Telex, VNI, and typing variants
- English preservation: ≥97% via auto-restore
- No clippy warnings, no compiler warnings in the addon

## Standards at a glance

```bash
make format        # cargo fmt
make lint          # cargo clippy -- -D warnings
make test          # Rust tests
make test-linux    # gtest + installer test
make build         # Rust core + Fcitx5 addon
```

### Commit format

```
type(scope): subject
```

Examples: `feat(engine): add shortcut table support`,
`fix(transform): correct ư vowel placement`, `docs: clarify FFI ownership`.

### PR checklist

- [ ] Code follows standards (`make format`, `make lint`)
- [ ] Tests added/updated
- [ ] `make test` and `make test-linux` pass
- [ ] Documentation updated if behaviour changed

## Contributing

1. **Read**: project-overview-pdr.md, then codebase-summary.md
2. **Understand**: system-architecture.md for the Fcitx5 boundary
3. **Code**: follow code-standards.md
4. **Test**: `make test && make test-linux`
5. **Commit**: Conventional Commits
6. **PR**: describe the bug/feature and how it was verified

## Maintenance

Update the matching doc in the same PR when you:
- add or move a module → `codebase-summary.md`
- add an FFI function → `code-standards.md`, `system-architecture.md`
- change the pipeline → `core-engine-algorithm.md`
- change validation rules → `validation-algorithm.md`
- change install/CLI behaviour → `install-linux.md`

## Support

- **Issues**: https://github.com/tungmv/hyprkey/issues
- **Discussions**: https://github.com/tungmv/hyprkey/discussions
- **License**: BSD-3-Clause

## Statistics

- **Rust**: ~24k lines (core engine + dictionaries + tests)
- **C++**: ~800 lines (addon, FFI bridge, keycode map)
- **Shell**: build, install, CLI, packaging, tests
- **Platforms**: Linux (Fcitx5, Wayland + X11)

---

**Last Updated**: 2025-12-14
**Repository**: https://github.com/tungmv/hyprkey
