#!/usr/bin/env python3
"""Minimal GTK4 text window used to exercise the IME end to end on Wayland.

Every change is mirrored to --out, so a test can type with `wtype` and then read
the entry contents back. F12 (or --seconds elapsing) closes the window.
"""
import argparse
import sys

import gi

gi.require_version("Gtk", "4.0")
from gi.repository import GLib, Gtk  # noqa: E402


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--out", default="/tmp/im-client.out")
    parser.add_argument("--seconds", type=float, default=30.0)
    parser.add_argument("--title", default="HyprKey e2e")
    args = parser.parse_args()

    app = Gtk.Application(application_id="org.hyprkey.TestClient")
    state = {}

    def dump(widget):
        with open(args.out, "w", encoding="utf-8") as handle:
            handle.write(widget.get_text())

    def on_activate(application):
        window = Gtk.ApplicationWindow(application=application)
        window.set_default_size(720, 120)
        window.set_title(args.title)

        entry = Gtk.Entry()
        entry.set_hexpand(True)
        entry.connect("changed", dump)
        state["entry"] = entry

        def on_key(controller, keyval, keycode, key_state):
            if keyval == 65481:  # F12
                dump(entry)
                application.quit()
                return True
            return False

        keys = Gtk.EventControllerKey()
        keys.connect("key-pressed", on_key)
        entry.add_controller(keys)

        window.set_child(entry)
        window.present()
        entry.grab_focus()

        open(args.out, "w", encoding="utf-8").close()
        GLib.timeout_add(int(args.seconds * 1000),
                         lambda: (dump(entry), application.quit(), False)[-1])

    app.connect("activate", on_activate)
    return app.run([sys.argv[0]])


if __name__ == "__main__":
    sys.exit(main())
