#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
if [[ -n "${HYPRKEY_PREFIX:-}" ]]; then
    PREFIX="$HYPRKEY_PREFIX"
elif [[ "$(basename "$SCRIPT_DIR")" == "hyprkey" && "$(basename "$(dirname "$SCRIPT_DIR")")" == "share" ]]; then
    PREFIX="$(cd "$SCRIPT_DIR/../.." && pwd)"
else
    PREFIX="$HOME/.local"
fi
CONFIG_HOME="${XDG_CONFIG_HOME:-$HOME/.config}"
STATE_DIR="$PREFIX/share/hyprkey"
PROFILE="$CONFIG_HOME/fcitx5/profile"
FCITX_CONFIG="$CONFIG_HOME/fcitx5/config"
PROFILE_BACKUP="$CONFIG_HOME/fcitx5/profile.hyprkey.bak"
FCITX_CONFIG_BACKUP="$CONFIG_HOME/fcitx5/config.hyprkey.bak"
SHELL_PROFILE="$HOME/.profile"
BLOCK_START="# >>> HyprKey Fcitx5 >>>"
BLOCK_END="# <<< HyprKey Fcitx5 <<<"
UNIT_DROPIN_DIR="$CONFIG_HOME/systemd/user/omarchy-fcitx5.service.d"
UNIT_DROPIN="$UNIT_DROPIN_DIR/50-hyprkey-addon-dir.conf"
UWSM_ENV_DIR="$CONFIG_HOME/uwsm/env.d"
UWSM_ENV="$UWSM_ENV_DIR/20-hyprkey-fcitx"

log() { printf '%s\n' "$*"; }
fail() { printf 'Error: %s\n' "$*" >&2; exit 1; }

restart_fcitx() {
    [[ "${HYPRKEY_SKIP_RESTART:-0}" == "1" ]] && return 0
    if systemctl --user is-enabled omarchy-fcitx5.service >/dev/null 2>&1; then
        systemctl --user daemon-reload >/dev/null 2>&1 || true
        systemctl --user restart omarchy-fcitx5.service >/dev/null 2>&1 || true
        sleep 1
        return 0
    fi
    command -v fcitx5-remote >/dev/null 2>&1 || return 0
    fcitx5-remote -r >/dev/null 2>&1 || true
    sleep 0.2
    fcitx5-remote -s hyprkey >/dev/null 2>&1 || true
}

profile_has_hyprkey() {
    [[ -f "$PROFILE" ]] || return 1
    awk '
        /^\[Groups\/[0-9][0-9]*\/Items\/[0-9][0-9]*\]$/ { in_item = 1; next }
        /^\[/ { in_item = 0 }
        in_item && $0 == "Name=hyprkey" { found = 1 }
        END { exit(found ? 0 : 1) }
    ' "$PROFILE"
}

configure_fcitx_profile() {
    mkdir -p "$(dirname "$PROFILE")"
    touch "$PROFILE"
    profile_has_hyprkey && return 0

    [[ -s "$PROFILE" && ! -f "$PROFILE_BACKUP" ]] && cp "$PROFILE" "$PROFILE_BACKUP"

    local group max_item next_item
    group="$(sed -n 's/^\[Groups\/\([0-9][0-9]*\)\]$/\1/p' "$PROFILE" | head -n 1)"
    if [[ -z "$group" ]]; then
        group="$(sed -n 's/^\[Groups\/\([0-9][0-9]*\)\/Items\/[0-9][0-9]*\]$/\1/p' "$PROFILE" | head -n 1)"
    fi

    if [[ -z "$group" ]]; then
        group=0
        {
            [[ ! -s "$PROFILE" ]] || printf '\n'
            printf '[Groups/0]\nName=Default\nDefault Layout=us\nDefaultIM=hyprkey\n'
            printf '\n[Groups/0/Items/0]\nName=keyboard-us\nLayout=\n'
        } >> "$PROFILE"
    fi

    max_item="$(sed -n "s|^\[Groups/$group/Items/\([0-9][0-9]*\)\]$|\1|p" "$PROFILE" | sort -n | tail -n 1)"
    if [[ -z "$max_item" ]]; then
        next_item=0
    else
        next_item=$((max_item + 1))
    fi

    {
        printf '\n[Groups/%s/Items/%s]\n' "$group" "$next_item"
        printf 'Name=hyprkey\nLayout=\n'
    } >> "$PROFILE"

    if ! sed -n '/^\[GroupOrder\]$/p' "$PROFILE" | head -n 1 | awk 'NF { found=1 } END { exit(found ? 0 : 1) }'; then
        printf '\n[GroupOrder]\n%s=Default\n' "$group" >> "$PROFILE"
    fi
}

remove_fcitx_profile_entry() {
    [[ -f "$PROFILE" ]] || return 0
    local tmp name="${1:-hyprkey}"
    tmp="$(mktemp "${PROFILE}.tmp.XXXXXX")"
    awk -v needle="Name=$name" '
        function flush() {
            if (!(section ~ /^\[Groups\/[0-9][0-9]*\/Items\/[0-9][0-9]*\]$/ && body ~ ("(^|\n)" needle "(\n|$)"))) {
                printf "%s", body
            }
            body = ""
        }
        /^\[/ { flush(); section = $0 }
        { body = body $0 ORS }
        END { flush() }
    ' "$PROFILE" > "$tmp"
    mv "$tmp" "$PROFILE"
}

# Fcitx5 only loads addons from the directories in FCITX_ADDON_DIRS or its own
# compiled-in addon dir. Setting FCITX_ADDON_DIRS replaces that search list, so
# the system dir has to stay in it, otherwise every packaged addon stops loading.
configure_addon_dir() {
    local literal sysdir unit_dir session_dir
    if [[ "$PREFIX" == "$HOME/.local" ]]; then
        literal='%h/.local/lib/fcitx5'
    else
        literal="$PREFIX/lib/fcitx5"
    fi

    sysdir="$(pkg-config --variable=libdir Fcitx5Core 2>/dev/null || true)"
    sysdir="${sysdir:-/usr/lib}/fcitx5"

    unit_dir="$CONFIG_HOME/systemd/user/omarchy-fcitx5.service.d"
    mkdir -p "$unit_dir"
    cat > "$unit_dir/50-hyprkey-addon-dir.conf" <<EOF
# Added by HyprKey so Fcitx5 finds the addon in $literal
[Service]
Environment=FCITX_ADDON_DIRS=$literal:$sysdir
EOF

    session_dir="$CONFIG_HOME/uwsm/env.d"
    mkdir -p "$session_dir"
    cat > "$session_dir/20-hyprkey-fcitx" <<EOF
# Added by HyprKey: extra Fcitx5 addon directory (takes effect at next login)
export FCITX_ADDON_DIRS=\$HOME/.local/lib/fcitx5:$sysdir
EOF
}

remove_addon_dir() {
    rm -f "$CONFIG_HOME/systemd/user/omarchy-fcitx5.service.d/50-hyprkey-addon-dir.conf"
    rm -f "$CONFIG_HOME/uwsm/env.d/20-hyprkey-fcitx"
}

# Ctrl+Space toggles Vietnamese input, and no modifier-only key silently turns the
# engine off. Omarchy ships Shift_L as a temporary "AltTrigger", which instead
# drops the engine for the rest of the word whenever a capital letter is typed.
configure_fcitx_hotkeys() {
    mkdir -p "$(dirname "$FCITX_CONFIG")"
    touch "$FCITX_CONFIG"
    [[ -s "$FCITX_CONFIG" && ! -f "$FCITX_CONFIG_BACKUP" ]] && cp "$FCITX_CONFIG" "$FCITX_CONFIG_BACKUP"

    python3 - "$FCITX_CONFIG" <<'PY'
"""Make Ctrl+Space the Vietnamese toggle and keep the engine on by default.

Omarchy binds Shift_L as a modifier-only "AltTrigger", which turns the engine
off in the middle of a word whenever a capital letter is typed. That line is
removed; everything else in the file is preserved.
"""
import sys

MANAGED_START = "# >>> HyprKey hotkeys >>>"
MANAGED_END = "# <<< HyprKey hotkeys <<<"

path = sys.argv[1]
with open(path, encoding="utf-8") as handle:
    lines = handle.read().splitlines()

# Split into a preamble and ordered sections. Only the marker lines of a
# previous run are dropped, so every other setting survives untouched.
preamble, sections = [], []
current = None
for line in lines:
    stripped = line.strip()
    if stripped in (MANAGED_START, MANAGED_END,
                    "# >>> Gõ Nhanh hotkeys >>>", "# <<< Gõ Nhanh hotkeys <<<"):
        continue
    if stripped.startswith("[") and stripped.endswith("]"):
        current = [stripped[1:-1], []]
        sections.append(current)
    elif current is None:
        preamble.append(line)
    else:
        current[1].append(line)


def get(name):
    for section in sections:
        if section[0] == name:
            return section
    return None


def set_values(name, values, keep_other=False):
    section = get(name)
    if section is None:
        section = [name, []]
        sections.append(section)
    if keep_other:
        kept = [line for line in section[1]
                if line.strip() and not any(line.strip().startswith(key + "=")
                                            for key in values)]
        section[1] = values + [""] + kept
    else:
        section[1] = values


def remove(name):
    global sections
    sections = [section for section in sections if section[0] != name]


set_values("Hotkey/TriggerKeys", ["0=Control+space"])
remove("Hotkey/AltTriggerKeys")

behavior = get("Behavior")
if behavior is None:
    behavior = ["Behavior", []]
    sections.append(behavior)
kept = [line for line in behavior[1] if not line.strip().startswith("ActiveByDefault")]
behavior[1] = ["ActiveByDefault=True"] + kept

out = list(preamble)
while out and not out[-1].strip():
    out.pop()
if out:
    out.append("")
out.extend([MANAGED_START, ""])

for name, body in sections:
    while body and not body[-1].strip():
        body.pop()
    out.append("[" + name + "]")
    out.extend(body)
    out.append("")

out.append(MANAGED_END)
with open(path, "w", encoding="utf-8") as handle:
    handle.write("\n".join(out).rstrip("\n") + "\n")
PY
}

configure_shell_profile() {
    local path_entry
    touch "$SHELL_PROFILE"
    if sed -n "\|^${BLOCK_START}$|p" "$SHELL_PROFILE" | head -n 1 | awk 'NF { found=1 } END { exit(found ? 0 : 1) }'; then
        return 0
    fi
    if [[ "$PREFIX" == "$HOME/.local" ]]; then
        path_entry='$HOME/.local/bin'
    else
        printf -v path_entry '%q' "$PREFIX/bin"
    fi
    {
        [[ ! -s "$SHELL_PROFILE" ]] || printf '\n'
        printf '%s\n' "$BLOCK_START"
        printf 'export GTK_IM_MODULE=fcitx\n'
        printf 'export QT_IM_MODULE=fcitx\n'
        printf 'export XMODIFIERS=@im=fcitx\n'
        printf 'export SDL_IM_MODULE=fcitx\n'
        printf 'export PATH=%s:$PATH\n' "$path_entry"
        printf '%s\n' "$BLOCK_END"
    } >> "$SHELL_PROFILE"
}

remove_shell_profile_block() {
    [[ -f "$SHELL_PROFILE" ]] || return 0
    local tmp start="${1:-$BLOCK_START}" end="${2:-$BLOCK_END}"
    tmp="$(mktemp "${SHELL_PROFILE}.tmp.XXXXXX")"
    awk -v start="$start" -v end="$end" '
        $0 == start && !capturing {
            capturing = 1
            buffered = $0 ORS
            next
        }
        capturing {
            buffered = buffered $0 ORS
            if ($0 == end) {
                capturing = 0
                buffered = ""
            }
            next
        }
        { print }
        END {
            if (capturing) {
                printf "%s", buffered
            }
        }
    ' "$SHELL_PROFILE" > "$tmp"
    mv "$tmp" "$SHELL_PROFILE"
}

# "Gõ Nhanh" (gonhanh) was HyprKey's previous name. Delete its files before
# installing, or Fcitx5 loads both input methods and stale session drop-ins
# keep advertising the old addon dir. User backups (*.gonhanh.bak) stay.
remove_previous_version() {
    rm -f "$PREFIX/lib/fcitx5/gonhanh.so" "$PREFIX/lib/libgonhanh_core.so" "$PREFIX/bin/gn"
    rm -f "$PREFIX/share/fcitx5/addon/gonhanh.conf" "$PREFIX/share/fcitx5/inputmethod/gonhanh.conf"
    rm -f "$CONFIG_HOME/systemd/user/omarchy-fcitx5.service.d/50-gonhanh-addon-dir.conf"
    rm -f "$CONFIG_HOME/uwsm/env.d/20-gonhanh-fcitx"
    rm -rf "$PREFIX/share/gonhanh" "$CONFIG_HOME/gonhanh"
    remove_fcitx_profile_entry gonhanh
    remove_shell_profile_block "# >>> Gõ Nhanh Fcitx5 >>>" "# <<< Gõ Nhanh Fcitx5 <<<"
    if [[ -f "$PROFILE" ]]; then
        sed -i 's/^DefaultIM=gonhanh$/DefaultIM=hyprkey/' "$PROFILE"
    fi
}

uninstall() {
    rm -f "$PREFIX/lib/fcitx5/hyprkey.so" "$PREFIX/lib/libhyprkey_core.so"
    rm -f "$PREFIX/share/fcitx5/addon/hyprkey.conf"
    rm -f "$PREFIX/share/fcitx5/inputmethod/hyprkey.conf"
    rm -f "$PREFIX/bin/hk"
    remove_previous_version
    remove_fcitx_profile_entry
    remove_shell_profile_block
    remove_addon_dir
    rm -rf "$CONFIG_HOME/hyprkey" "$STATE_DIR"
    restart_fcitx
    log "✓ Đã gỡ cài đặt HyprKey; cấu hình Fcitx khác được giữ nguyên."
}

resolve_sources() {
    if [[ -f "$SCRIPT_DIR/lib/hyprkey.so" ]]; then
        SOURCE_ROOT="$SCRIPT_DIR"
        LIB_DIR="$SOURCE_ROOT/lib"
        DATA_DIR="$SOURCE_ROOT/share/fcitx5"
        CLI_SOURCE="$SOURCE_ROOT/hyprkey-cli.sh"
    else
        SOURCE_ROOT="$(dirname "$SCRIPT_DIR")"
        LIB_DIR="$SOURCE_ROOT/build"
        DATA_DIR="$SOURCE_ROOT/data"
        CLI_SOURCE="$SOURCE_ROOT/scripts/hyprkey-cli.sh"
    fi

    RUST_LIBRARY="$LIB_DIR/libhyprkey_core.so"
    if [[ ! -f "$RUST_LIBRARY" ]]; then
        for candidate in \
            "$SOURCE_ROOT/../../core/target/release/libhyprkey_core.so" \
            "$SOURCE_ROOT/../../core/target/debug/libhyprkey_core.so"; do
            if [[ -f "$candidate" ]]; then
                RUST_LIBRARY="$candidate"
                break
            fi
        done
    fi

    [[ -f "$LIB_DIR/hyprkey.so" ]] || fail "Không tìm thấy hyprkey.so"
    [[ -f "$RUST_LIBRARY" ]] || fail "Không tìm thấy libhyprkey_core.so"
    [[ -f "$CLI_SOURCE" ]] || fail "Không tìm thấy hyprkey-cli.sh"
}

install_files() {
    local addon_config input_method_config version
    if [[ -f "$DATA_DIR/addon/hyprkey.conf" ]]; then
        addon_config="$DATA_DIR/addon/hyprkey.conf"
        input_method_config="$DATA_DIR/inputmethod/hyprkey.conf"
    else
        addon_config="$DATA_DIR/hyprkey-addon.conf"
        input_method_config="$DATA_DIR/hyprkey.conf"
    fi
    [[ -f "$addon_config" ]] || fail "Thiếu cấu hình addon Fcitx5"
    [[ -f "$input_method_config" ]] || fail "Thiếu cấu hình input method Fcitx5"

    mkdir -p "$PREFIX/lib/fcitx5" "$PREFIX/share/fcitx5/addon"
    mkdir -p "$PREFIX/share/fcitx5/inputmethod" "$PREFIX/bin" "$STATE_DIR"
    install -m 0755 "$LIB_DIR/hyprkey.so" "$PREFIX/lib/fcitx5/hyprkey.so"
    install -m 0755 "$RUST_LIBRARY" "$PREFIX/lib/libhyprkey_core.so"
    install -m 0644 "$addon_config" "$PREFIX/share/fcitx5/addon/hyprkey.conf"
    install -m 0644 "$input_method_config" "$PREFIX/share/fcitx5/inputmethod/hyprkey.conf"
    install -m 0755 "$CLI_SOURCE" "$PREFIX/bin/hk"
    install -m 0755 "$SCRIPT_DIR/install.sh" "$STATE_DIR/install.sh"

    version="${HYPRKEY_VERSION:-}"
    if [[ -z "$version" && -f "$SCRIPT_DIR/VERSION" ]]; then
        version="$(sed -n '1p' "$SCRIPT_DIR/VERSION")"
    fi
    printf '%s\n' "${version#v}" > "$STATE_DIR/version"
}

case "${1:-}" in
    -u|--uninstall)
        uninstall
        exit 0
        ;;
    "") ;;
    *) fail "Tuỳ chọn không hợp lệ: $1" ;;
esac

resolve_sources
remove_previous_version
install_files
configure_fcitx_profile
configure_addon_dir
configure_fcitx_hotkeys
configure_shell_profile
restart_fcitx
log "✓ Đã cài HyprKey mà không thay đổi các input method Fcitx hiện có."
log "  Ctrl+Space bật/tắt tiếng Việt; Super+I vẫn chuyển input method."
