#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PREFIX="${HYPRKEY_PREFIX:-$(cd "$SCRIPT_DIR/.." && pwd)}"
CONFIG_HOME="${XDG_CONFIG_HOME:-$HOME/.config}"
STATE_DIR="$PREFIX/share/hyprkey"
METHOD_FILE="$CONFIG_HOME/hyprkey/method"
VERSION="$(sed -n '1p' "$STATE_DIR/version" 2>/dev/null || true)"
VERSION="${VERSION:-unknown}"

usage() {
    cat <<'EOF'
HyprKey - Vietnamese Input Method

Cách dùng: hk [lệnh]

  on           Chọn và bật HyprKey
  off          Tắt HyprKey nếu đang được chọn
  toggle       Bật/tắt HyprKey (mặc định)
  telex        Chuyển sang Telex và bật HyprKey
  vni          Chuyển sang VNI và bật HyprKey
  status       Xem trạng thái riêng của HyprKey
  update       Cài bản phát hành Linux mới nhất
  uninstall    Gỡ HyprKey, giữ nguyên input method khác
  version      Xem phiên bản
  help         Hiển thị trợ giúp
EOF
}

fail() { printf 'Lỗi: %s\n' "$*" >&2; exit 1; }

require_remote() {
    command -v fcitx5-remote >/dev/null 2>&1 ||
        fail "Không tìm thấy fcitx5-remote. Hãy cài Fcitx5 và đăng nhập lại."
}

current_im() {
    fcitx5-remote -n 2>/dev/null || true
}

state() {
    fcitx5-remote 2>/dev/null || true
}

is_active() {
    [[ "$(current_im)" == "hyprkey" && "$(state)" == "2" ]]
}

show_status() {
    require_remote
    local method active_name
    method="$(sed -n '1p' "$METHOD_FILE" 2>/dev/null || true)"
    method="${method:-telex}"
    active_name="$(current_im)"
    if is_active; then
        printf '● BẬT │ %s │ hyprkey\n' "$method"
    elif [[ -n "$active_name" ]]; then
        printf '○ TẮT │ %s │ input method hiện tại: %s\n' "$method" "$active_name"
    else
        printf '○ TẮT │ %s\n' "$method"
    fi
}

activate() {
    require_remote
    fcitx5-remote -s hyprkey >/dev/null 2>&1 ||
        fail "Fcitx5 chưa nhận addon hyprkey. Hãy đăng nhập lại hoặc chạy fcitx5 -r."
}

set_method() {
    local method="$1"
    mkdir -p "$(dirname "$METHOD_FILE")"
    printf '%s\n' "$method" > "$METHOD_FILE"
    require_remote
    fcitx5-remote -r >/dev/null 2>&1 || fail "Không thể tải lại Fcitx5"
    sleep 0.2
    activate
    show_status
}

case "${1:-toggle}" in
    on)
        activate
        show_status
        ;;
    off)
        require_remote
        if is_active; then
            fcitx5-remote -c >/dev/null 2>&1 || fail "Không thể tắt HyprKey"
        fi
        show_status
        ;;
    toggle)
        require_remote
        if is_active; then
            fcitx5-remote -c >/dev/null 2>&1 || fail "Không thể tắt HyprKey"
        else
            activate
        fi
        show_status
        ;;
    telex|vni)
        set_method "$1"
        ;;
    status)
        show_status
        ;;
    version|-v|--version)
        printf 'HyprKey v%s\n' "$VERSION"
        ;;
    update)
        command -v curl >/dev/null 2>&1 || fail "Không tìm thấy curl"
        curl -fsSL https://raw.githubusercontent.com/tungmv/hyprkey/main/scripts/setup/linux.sh | bash
        ;;
    uninstall)
        [[ -x "$STATE_DIR/install.sh" ]] || fail "Không tìm thấy trình gỡ cài đặt"
        exec "$STATE_DIR/install.sh" --uninstall
        ;;
    help|-h|--help)
        usage
        ;;
    *)
        usage >&2
        fail "Lệnh không hợp lệ: $1"
        ;;
esac
