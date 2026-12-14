# ============================================================================
# HyprKey - Vietnamese Input Method for Linux (Fcitx5)
# ============================================================================

.DEFAULT_GOAL := help

# Version from git tag
TAG := $(shell git describe --tags --abbrev=0 --match "v*" --exclude "v*-pre*" 2>/dev/null || echo v0.0.0)
VER := $(subst v,,$(TAG))
NEXT_PATCH := $(shell echo $(VER) | awk -F. '{print $$1"."$$2"."$$3+1}')
NEXT_MINOR := $(shell echo $(VER) | awk -F. '{print $$1"."$$2+1".0"}')
NEXT_MAJOR := $(shell echo $(VER) | awk -F. '{print $$1+1".0.0"}')

LINUX := platforms/linux

# ============================================================================
# Help
# ============================================================================

.PHONY: help
help:
	@echo "⚡ HyprKey - Vietnamese Input Method for Linux"
	@echo ""
	@echo "Usage: make [target]"
	@echo ""
	@echo "\033[1;32mDev:\033[0m"
	@echo "  test         Run Rust tests"
	@echo "  test-linux   Run Fcitx5 addon tests (gtest + installer)"
	@echo "  test-dict    Vendored Funput engine/core test suites"
	@echo "  test-e2e     End-to-end Wayland test (needs a live session)"
	@echo "  format       Format code (Rust)"
	@echo "  lint         Check lint (clippy)"
	@echo "  build        Build Rust core + Fcitx5 addon"
	@echo "  clean        Clean artifacts"
	@echo ""
	@echo "\033[1;32mInstall:\033[0m"
	@echo "  run          Build + install + activate HyprKey (live session)"
	@echo "  install      Build + install for current user"
	@echo "  uninstall    Remove the user-local install"
	@echo "  package      Build release tarball (hyprkey-linux.tar.gz)"
	@echo ""
	@echo "\033[1;32mRelease:\033[0m"
	@echo "  release       Patch  $(TAG) → v$(NEXT_PATCH)"
	@echo "  release-minor Minor  $(TAG) → v$(NEXT_MINOR)"
	@echo "  release-major Major  $(TAG) → v$(NEXT_MAJOR)"
	@echo "  pre-release   Trigger pre-release build on CI"

# ============================================================================
# Development
# ============================================================================

.PHONY: test test-linux test-dict test-e2e format lint build clean all
all: test build

test:
	@cd core && cargo test

test-linux:
	@$(LINUX)/scripts/test.sh

test-dict:
	@./scripts/test/dict.sh

test-e2e:
	@$(LINUX)/tests/e2e-wayland.sh

format:
	@cd core && cargo fmt

lint:
	@cd core && cargo clippy -- -D warnings

build: format ## Build core + Fcitx5 addon
	@$(LINUX)/scripts/build.sh

clean: ## Clean build artifacts
	@cd core && cargo clean
	@rm -rf $(LINUX)/build
	@echo "✅ Cleaned build artifacts"

# ============================================================================
# Install
# ============================================================================

.PHONY: run install uninstall package
run: install ## Build, install, restart Fcitx5 and activate HyprKey
	@bin="$${HYPRKEY_PREFIX:-$$HOME/.local}/bin/hk"; "$$bin" on

install: build ## Build + install for the current user
	@$(LINUX)/scripts/install.sh

uninstall: ## Remove the user-local install
	@$(LINUX)/scripts/install.sh --uninstall

package: ## Build the release tarball
	@$(LINUX)/scripts/package.sh "$(TAG)" "$(LINUX)/hyprkey-linux.tar.gz"

# ============================================================================
# Release (auto-versioning from git tags)
# ============================================================================

.PHONY: release release-minor release-major pre-release

release: ## Patch release (1.0.9 → 1.0.10)
	@git pull --rebase origin main --tags
	@echo "$(TAG) → v$(NEXT_PATCH)"
	@git add -A && git commit -m "release: v$(NEXT_PATCH)" --allow-empty
	@./scripts/release/notes.sh v$(NEXT_PATCH) > /tmp/release_notes.md
	@git tag -a v$(NEXT_PATCH) -F /tmp/release_notes.md --cleanup=verbatim
	@git push origin main v$(NEXT_PATCH)
	@echo "→ https://github.com/tony/hyprkey/releases"

release-minor: ## Minor release (1.0.9 → 1.1.0)
	@git pull --rebase origin main --tags
	@echo "$(TAG) → v$(NEXT_MINOR)"
	@git add -A && git commit -m "release: v$(NEXT_MINOR)" --allow-empty
	@./scripts/release/notes.sh v$(NEXT_MINOR) > /tmp/release_notes.md
	@git tag -a v$(NEXT_MINOR) -F /tmp/release_notes.md --cleanup=verbatim
	@git push origin main v$(NEXT_MINOR)
	@echo "→ https://github.com/tony/hyprkey/releases"

release-major: ## Major release (1.0.9 → 2.0.0)
	@git pull --rebase origin main --tags
	@echo "$(TAG) → v$(NEXT_MAJOR)"
	@git add -A && git commit -m "release: v$(NEXT_MAJOR)" --allow-empty
	@./scripts/release/notes.sh v$(NEXT_MAJOR) > /tmp/release_notes.md
	@git tag -a v$(NEXT_MAJOR) -F /tmp/release_notes.md --cleanup=verbatim
	@git push origin main v$(NEXT_MAJOR)
	@echo "→ https://github.com/tony/hyprkey/releases"

pre-release: ## Trigger pre-release build on CI
	@gh workflow run pre-release.yml -R tony/hyprkey
	@echo "✅ Pre-release build triggered"
	@echo "→ https://github.com/tony/hyprkey/actions/workflows/pre-release.yml"
