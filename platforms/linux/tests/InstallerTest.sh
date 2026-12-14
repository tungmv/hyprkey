#!/usr/bin/env bash
set -euo pipefail

# Keep installer writes inside each fixture HOME (CI runners export XDG_CONFIG_HOME).
unset XDG_CONFIG_HOME

LINUX_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
TEST_ROOT="$(mktemp -d)"
trap 'rm -rf "$TEST_ROOT"' EXIT

make_fixture() {
    local root="$1"
    mkdir -p "$root/lib" "$root/share/fcitx5/addon" "$root/share/fcitx5/inputmethod"
    printf 'addon' > "$root/lib/hyprkey.so"
    printf 'core' > "$root/lib/libhyprkey_core.so"
    cp "$LINUX_DIR/data/hyprkey-addon.conf" "$root/share/fcitx5/addon/hyprkey.conf"
    cp "$LINUX_DIR/data/hyprkey.conf" "$root/share/fcitx5/inputmethod/hyprkey.conf"
    cp "$LINUX_DIR/scripts/install.sh" "$root/install.sh"
    cp "$LINUX_DIR/scripts/hyprkey-cli.sh" "$root/hyprkey-cli.sh"
    printf '9.9.9\n' > "$root/VERSION"
}

assert_once() {
    local pattern="$1" file="$2"
    local count
    count="$(awk -v pattern="$pattern" '$0 == pattern { count++ } END { print count + 0 }' "$file")"
    if [[ "$count" != "1" ]]; then
        printf 'Expected exactly one %q in %s, found %s:\n' "$pattern" "$file" "$count" >&2
        sed -n '1,160p' "$file" >&2
        return 1
    fi
}

PACKAGE="$TEST_ROOT/hyprkey-linux"
make_fixture "$PACKAGE"

# Existing Bamboo profile remains byte-for-byte present around the appended item.
HOME_ONE="$TEST_ROOT/home-existing"
mkdir -p "$HOME_ONE/.config/fcitx5"
cat > "$HOME_ONE/.config/fcitx5/profile" <<'EOF'
[Groups/0]
Name=Default
Default Layout=us
DefaultIM=bamboo

[Groups/0/Items/0]
Name=keyboard-us
Layout=

[Groups/0/Items/1]
Name=bamboo
Layout=

[GroupOrder]
0=Default
EOF
HYPRKEY_SKIP_RESTART=1 HOME="$HOME_ONE" bash "$PACKAGE/install.sh"
HYPRKEY_SKIP_RESTART=1 HOME="$HOME_ONE" bash "$PACKAGE/install.sh"
assert_once "Name=bamboo" "$HOME_ONE/.config/fcitx5/profile"
assert_once "Name=hyprkey" "$HOME_ONE/.config/fcitx5/profile"
assert_once "# >>> HyprKey Fcitx5 >>>" "$HOME_ONE/.profile"
[[ -x "$HOME_ONE/.local/bin/hk" ]]
[[ "$(HOME="$HOME_ONE" "$HOME_ONE/.local/bin/hk" version)" == "HyprKey v9.9.9" ]]

# CLI selects HyprKey specifically instead of reporting another active IM as HyprKey.
FAKE_BIN="$TEST_ROOT/fake-bin"
mkdir -p "$FAKE_BIN"
cat > "$FAKE_BIN/fcitx5-remote" <<'EOF'
#!/usr/bin/env bash
case "${1:-}" in
    -n) sed -n '1p' "$HOME/current-im" 2>/dev/null || true ;;
    -s) printf '%s\n' "$2" > "$HOME/current-im"; printf '2\n' > "$HOME/fcitx-state" ;;
    -c) printf '1\n' > "$HOME/fcitx-state" ;;
    -r) ;;
    "") sed -n '1p' "$HOME/fcitx-state" 2>/dev/null || printf '1\n' ;;
    *) exit 2 ;;
esac
EOF
chmod +x "$FAKE_BIN/fcitx5-remote"
printf 'bamboo\n' > "$HOME_ONE/current-im"
printf '2\n' > "$HOME_ONE/fcitx-state"
CLI_PATH="$HOME_ONE/.local/bin/hk"
status_output="$(PATH="$FAKE_BIN:$PATH" HOME="$HOME_ONE" "$CLI_PATH" status)"
[[ "$status_output" == *"○ TẮT"* && "$status_output" == *"bamboo"* ]]
PATH="$FAKE_BIN:$PATH" HOME="$HOME_ONE" "$CLI_PATH" on >/dev/null
[[ "$(sed -n '1p' "$HOME_ONE/current-im")" == "hyprkey" ]]
PATH="$FAKE_BIN:$PATH" HOME="$HOME_ONE" "$CLI_PATH" vni >/dev/null
[[ "$(sed -n '1p' "$HOME_ONE/.config/hyprkey/method")" == "vni" ]]
PATH="$FAKE_BIN:$PATH" HOME="$HOME_ONE" "$CLI_PATH" off >/dev/null
[[ "$(sed -n '1p' "$HOME_ONE/fcitx-state")" == "1" ]]
if PATH="$FAKE_BIN:$PATH" HOME="$HOME_ONE" "$CLI_PATH" unknown >/dev/null 2>&1; then
    printf 'Unknown CLI command unexpectedly succeeded\n' >&2
    exit 1
fi

# Empty and malformed profiles are preserved and receive one valid HyprKey item.
for case_name in empty malformed; do
    case_home="$TEST_ROOT/home-$case_name"
    mkdir -p "$case_home/.config/fcitx5"
    if [[ "$case_name" == "malformed" ]]; then
        printf 'user-owned malformed line\n[Partial\n' > "$case_home/.config/fcitx5/profile"
    fi
    HYPRKEY_SKIP_RESTART=1 HOME="$case_home" bash "$PACKAGE/install.sh"
    assert_once "Name=hyprkey" "$case_home/.config/fcitx5/profile"
    if [[ "$case_name" == "malformed" ]]; then
        sed -n '/^user-owned malformed line$/p' "$case_home/.config/fcitx5/profile" | awk 'NF { ok=1 } END { exit(ok ? 0 : 1) }'
    fi
done

# XDG_CONFIG_HOME is shared by the CLI and the Fcitx engine method loader.
HOME_XDG="$TEST_ROOT/home-xdg"
XDG_DIR="$TEST_ROOT/xdg-config"
mkdir -p "$HOME_XDG"
HYPRKEY_SKIP_RESTART=1 HOME="$HOME_XDG" XDG_CONFIG_HOME="$XDG_DIR" bash "$PACKAGE/install.sh"
XDG_CLI="$HOME_XDG/.local/bin/hk"
PATH="$FAKE_BIN:$PATH" HOME="$HOME_XDG" XDG_CONFIG_HOME="$XDG_DIR" "$XDG_CLI" vni >/dev/null
[[ "$(sed -n '1p' "$XDG_DIR/hyprkey/method")" == "vni" ]]
[[ -f "$XDG_DIR/fcitx5/profile" ]]
HYPRKEY_SKIP_RESTART=1 PATH="$FAKE_BIN:$PATH" HOME="$HOME_XDG" XDG_CONFIG_HOME="$XDG_DIR" "$XDG_CLI" uninstall >/dev/null

# A custom prefix remains self-describing: hk finds version/uninstaller without
# requiring HYPRKEY_PREFIX to remain exported, and ~/.profile uses that prefix.
HOME_PREFIX="$TEST_ROOT/home-prefix"
CUSTOM_PREFIX="$TEST_ROOT/custom-prefix"
mkdir -p "$HOME_PREFIX"
HYPRKEY_SKIP_RESTART=1 HYPRKEY_PREFIX="$CUSTOM_PREFIX" HOME="$HOME_PREFIX" bash "$PACKAGE/install.sh"
CUSTOM_CLI="$CUSTOM_PREFIX/bin/hk"
[[ "$(HOME="$HOME_PREFIX" "$CUSTOM_CLI" version)" == "HyprKey v9.9.9" ]]
expected_path="export PATH=$CUSTOM_PREFIX/bin:\$PATH"
assert_once "$expected_path" "$HOME_PREFIX/.profile"

# An unmatched managed-block start marker is user data, not permission to
# discard the rest of ~/.profile during uninstall.
cat > "$HOME_PREFIX/.profile" <<'EOF'
export USER_SETTING=keep-before
# >>> HyprKey Fcitx5 >>>
export USER_SETTING_AFTER=keep-after
EOF
cp "$HOME_PREFIX/.profile" "$TEST_ROOT/unmatched-profile.expected"
HYPRKEY_SKIP_RESTART=1 PATH="$FAKE_BIN:$PATH" HOME="$HOME_PREFIX" "$CUSTOM_CLI" uninstall >/dev/null
cmp "$TEST_ROOT/unmatched-profile.expected" "$HOME_PREFIX/.profile"
[[ ! -e "$CUSTOM_CLI" ]]

# Uninstall removes only HyprKey-owned state and leaves Bamboo/profile content.
HYPRKEY_SKIP_RESTART=1 PATH="$FAKE_BIN:$PATH" HOME="$HOME_ONE" "$HOME_ONE/.local/bin/hk" uninstall
assert_once "Name=bamboo" "$HOME_ONE/.config/fcitx5/profile"
if sed -n '/^Name=hyprkey$/p' "$HOME_ONE/.config/fcitx5/profile" | awk 'NF { found=1 } END { exit(found ? 0 : 1) }'; then
    printf 'HyprKey profile entry survived uninstall\n' >&2
    exit 1
fi
[[ ! -e "$HOME_ONE/.local/bin/hk" ]]

# Hotkeys: Ctrl+Space toggles the engine and the lone-Shift alt trigger is gone.
HOME_HOTKEY="$TEST_ROOT/home-hotkey"
mkdir -p "$HOME_HOTKEY/.config/fcitx5"
cat > "$HOME_HOTKEY/.config/fcitx5/config" <<'CONF'
[Hotkey/TriggerKeys]
0=Zenkaku_Hankaku
1=Hangul

[Hotkey/AltTriggerKeys]
0=Shift_L

[Behavior]
ActiveByDefault=False
ShareInputState=No
CONF
HYPRKEY_SKIP_RESTART=1 HOME="$HOME_HOTKEY" bash "$PACKAGE/install.sh" >/dev/null
HOTKEYS="$HOME_HOTKEY/.config/fcitx5/config"
grep -qx '0=Control+space' "$HOTKEYS"
if grep -qx '0=Shift_L' "$HOTKEYS"; then
    printf 'Lone-Shift alt trigger survived install\n' >&2
    exit 1
fi
grep -qx 'ActiveByDefault=True' "$HOTKEYS"
grep -qx 'ShareInputState=No' "$HOTKEYS"
assert_once '# >>> HyprKey hotkeys >>>' "$HOTKEYS"

# The addon directory is advertised to Fcitx5 (session env + systemd drop-in).
[[ -f "$HOME_HOTKEY/.local/share/hyprkey/version" ]]
# The session fragment must keep the system addon dir in the search list, or
# every packaged Fcitx5 addon stops loading.
grep -qx 'export FCITX_ADDON_DIRS=$HOME/.local/lib/fcitx5:.*fcitx5' \
    "$HOME_HOTKEY/.config/uwsm/env.d/20-hyprkey-fcitx"
assert_once "# Added by HyprKey: extra Fcitx5 addon directory (takes effect at next login)" \
    "$HOME_HOTKEY/.config/uwsm/env.d/20-hyprkey-fcitx"
grep -qx 'Environment=FCITX_ADDON_DIRS=%h/.local/lib/fcitx5:.*fcitx5' \
    "$HOME_HOTKEY/.config/systemd/user/omarchy-fcitx5.service.d/50-hyprkey-addon-dir.conf"

# Re-running keeps one managed hotkey block.
HYPRKEY_SKIP_RESTART=1 HOME="$HOME_HOTKEY" bash "$PACKAGE/install.sh" >/dev/null
assert_once '# >>> HyprKey hotkeys >>>' "$HOTKEYS"
assert_once '0=Control+space' "$HOTKEYS"

# A previous Gõ Nhanh (gonhanh) install is deleted before HyprKey installs,
# so Fcitx5 does not load both input methods.
HOME_LEGACY="$TEST_ROOT/home-legacy"
mkdir -p "$HOME_LEGACY/.local/lib/fcitx5" "$HOME_LEGACY/.local/share/fcitx5/addon" \
    "$HOME_LEGACY/.local/share/fcitx5/inputmethod" "$HOME_LEGACY/.local/share/gonhanh" \
    "$HOME_LEGACY/.local/bin" "$HOME_LEGACY/.config/fcitx5" "$HOME_LEGACY/.config/gonhanh" \
    "$HOME_LEGACY/.config/systemd/user/omarchy-fcitx5.service.d" "$HOME_LEGACY/.config/uwsm/env.d"
LEGACY_FILES=(
    .local/lib/fcitx5/gonhanh.so .local/lib/libgonhanh_core.so .local/bin/gn
    .local/share/fcitx5/addon/gonhanh.conf .local/share/fcitx5/inputmethod/gonhanh.conf
    .local/share/gonhanh/install.sh .config/gonhanh/method
    .config/systemd/user/omarchy-fcitx5.service.d/50-gonhanh-addon-dir.conf
    .config/uwsm/env.d/20-gonhanh-fcitx
)
for f in "${LEGACY_FILES[@]}"; do printf 'old\n' > "$HOME_LEGACY/$f"; done
cat > "$HOME_LEGACY/.config/fcitx5/profile" <<'EOF'
[Groups/0]
Name=Default
DefaultIM=gonhanh

[Groups/0/Items/0]
Name=keyboard-us
Layout=

[Groups/0/Items/1]
Name=gonhanh
Layout=

[GroupOrder]
0=Default
EOF
cat > "$HOME_LEGACY/.profile" <<'EOF'
# >>> Gõ Nhanh Fcitx5 >>>
export GTK_IM_MODULE=fcitx
# <<< Gõ Nhanh Fcitx5 <<<
EOF
cat > "$HOME_LEGACY/.config/fcitx5/config" <<'EOF'
# >>> Gõ Nhanh hotkeys >>>
[Hotkey/TriggerKeys]
0=Control+space
# <<< Gõ Nhanh hotkeys <<<
EOF
HYPRKEY_SKIP_RESTART=1 HOME="$HOME_LEGACY" bash "$PACKAGE/install.sh" >/dev/null
for f in "${LEGACY_FILES[@]}"; do
    if [[ -e "$HOME_LEGACY/$f" ]]; then
        printf 'Previous gonhanh file survived install: %s\n' "$f" >&2
        exit 1
    fi
done
[[ ! -e "$HOME_LEGACY/.config/gonhanh" && ! -e "$HOME_LEGACY/.local/share/gonhanh" ]]
assert_once "Name=hyprkey" "$HOME_LEGACY/.config/fcitx5/profile"
grep -qx 'DefaultIM=hyprkey' "$HOME_LEGACY/.config/fcitx5/profile"
assert_once "# >>> HyprKey Fcitx5 >>>" "$HOME_LEGACY/.profile"
[[ -x "$HOME_LEGACY/.local/bin/hk" ]]
if grep -q 'Gõ Nhanh' "$HOME_LEGACY/.profile" "$HOME_LEGACY/.config/fcitx5/config"; then
    printf 'Legacy Gõ Nhanh markers survived install\n' >&2
    exit 1
fi

printf 'Installer tests passed\n'
