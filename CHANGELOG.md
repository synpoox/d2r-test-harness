# Changelog

## Unreleased

- Runs on loader 1.4.0: the harness no longer writes into D2RCore there, and the log names the input route.
- The virtual pad reaches plugins in any folder under the game folder, mod-scoped plugins included.
- Background controller menus use their own cursor after a click. D-pad navigation no longer moves the desktop pointer, and virtual clicks leave mouse capture with the foreground app.
- Virtual XInput pad and held keys, driven by `tools/pad.py`; other plugins loaded before the harness read the held keys too.
- First version: the harness protocol's cursor, modifiers, focus and console, with the game's sound muted.
