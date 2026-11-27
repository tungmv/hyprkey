#!/usr/bin/env bash
# End-to-end check of GoNhanh inside a real Wayland client.
#
# Types Vietnamese into a freshly spawned window with wtype and reads the result
# back, so it covers what the Rust and headless tests cannot: the real Wayland
# input-method protocol, focus handling, and how a concrete client renders the
# preedit.
#
# Usage:
#   ./tests/e2e-wayland.sh                 # GTK4 entry (client-side preedit)
#   TARGET=terminal ./tests/e2e-wayland.sh # foot (no preedit support)
#
# Requirements: a running Hyprland session with Fcitx5 + GoNhanh installed,
# wtype, hyprctl, python3 and either python-gobject + gtk4 or foot.
set -uo pipefail
export PATH="${HOME}/.local/bin:${PATH}"

TARGET="${TARGET:-gtk}"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
WORK="$(mktemp -d)"
OUT="$WORK/text.txt"
# A unique title keeps this run's window apart from any earlier one.
TITLE="GoNhanh e2e $$"

fail() { printf 'FAIL: %s\n' "$*" >&2; exit 1; }
cleanup() {
    [[ -n ${CLIENT_PID:-} ]] && kill "$CLIENT_PID" 2>/dev/null
    rm -rf "$WORK"
}
trap cleanup EXIT

for tool in wtype hyprctl fcitx5-remote python3; do
    command -v "$tool" >/dev/null || fail "$tool is required"
done

# Select Vietnamese input and make sure it is active: the engine starts inactive
# when an earlier window or Ctrl+Space left the group on keyboard-us.
fcitx5-remote -s gonhanh >/dev/null 2>&1
sleep 0.5
[[ $(fcitx5-remote 2>/dev/null) == 2 ]] || fcitx5-remote -o >/dev/null 2>&1
engine="$(fcitx5-remote -n 2>/dev/null)"
[[ $engine == gonhanh ]] || fail "Fcitx5 input method is '$engine'; run: gn on"
[[ $(fcitx5-remote 2>/dev/null) == 2 ]] || fail "GoNhanh is off; press Ctrl+Space"

if [[ $TARGET == terminal ]]; then
    command -v foot >/dev/null || fail "foot is required for TARGET=terminal"
    cat > "$WORK/inner.sh" <<'EOS'
#!/usr/bin/env bash
# Read one line, then dump exactly what the terminal received.
read -r -t 60 line
printf '%s' "$line" > "$1"
EOS
    chmod +x "$WORK/inner.sh"
    foot --app-id=gonhanh-e2e --title="$TITLE" -e "$WORK/inner.sh" "$OUT" \
        >"$WORK/client.log" 2>&1 &
    CLIENT_PID=$!
else
    GTK_IM_MODULE=fcitx python3 "$HERE/im-client.py" --out "$OUT" --seconds 120 \
        --title "$TITLE" >"$WORK/client.log" 2>&1 &
    CLIENT_PID=$!
fi

# Wait for the window, then focus it: typing must never land in another app.
address=""
for _ in $(seq 40); do
    address="$(hyprctl clients -j | TITLE="$TITLE" python3 -c '
import json, os, sys
wanted = os.environ["TITLE"]
for client in json.load(sys.stdin):
    if wanted in (client.get("title") or ""):
        print(client["address"])
        break
')"
    [[ -n $address ]] && break
    sleep 0.25
done
[[ -n $address ]] || fail "the test window never appeared: $(cat "$WORK/client.log")"
hyprctl dispatch focuswindow "address:$address" >/dev/null
sleep 1
fcitx5-remote -o >/dev/null 2>&1
fcitx5-remote -s gonhanh >/dev/null 2>&1

# Type one character at a time. Sending a whole string at once outruns the
# Wayland input-method round trip, which no human typist ever does.
TYPE_DELAY="${TYPE_DELAY:-120}"
send() {
    local text=$1 i
    for ((i = 0; i < ${#text}; i++)); do
        local ch=${text:i:1}
        if [[ $ch == " " ]]; then
            wtype -k space
        else
            wtype -d 40 "$ch"
        fi
        sleep "0.$(printf '%03d' "$TYPE_DELAY")"
    done
}
keys() { wtype -d 40 "$@"; sleep 0.4; }

send "vieejt "      # tone mark
send "hoaf "        # modern tone placement on oa
send "nguwowif "    # ư/ơ horn plus a tone
send "textbook "    # English auto-restore on space
send "Haf "         # capital initial letter stays Vietnamese
send "user"         # ESC restores the raw keystrokes
keys -k Escape
send " "
keys -k Return

sleep 2
got="$(tr -d '\033' < "$OUT" 2>/dev/null)"
want="việt hoà người textbook Hà user "

if [[ $got == "$want" ]]; then
    printf 'ok   %-8s client → %s\n' "$TARGET" "$got"
    echo "End-to-end check passed"
    exit 0
fi
printf 'FAIL %s client\n  got  %q\n  want %q\n' "$TARGET" "$got" "$want"
echo "End-to-end check failed"
exit 1
