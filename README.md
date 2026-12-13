# d2r-test-harness

A test-only D2RLoader plugin. It is the plugin side of d2rAI-toolkit's harness protocol
(`docs/testing.md` there), so the toolkit's `game_ctl.py` and `game_checks.py` can click, hold modifiers and send console
lines in a game slot without the real mouse or keyboard.

**Never ship this to players.** Install it only into a game slot. It needs no changes to the plugins under test.

## What it does

It stays idle unless `d2r-testharness.txt` sits next to the DLL (`game_ctl.py harness on` creates it). When on, it:

- answers the game's cursor, key and focus queries by swapping USER32 entries in the import tables of the game image,
  the plugins and, up to loader 1.3.x, `D2RCore.dll`, so it uses no game addresses and needs no update for a new build.
  Loader 1.4.0 ends the game on any write into `D2RCore.dll`, so there the harness leaves it untouched; D2RCore reads no
  cursor, mouse button or modifier (only its own console keys and the foreground). The plugin log names the route at load;
- runs console lines on the UI thread and appends each line and `handled` or `refused` to
  `d2r-testharness-console.txt`. A command's own output goes to that plugin's log, not to this file;
- feeds a [virtual pad and held keys](#virtual-pad-and-held-keys) from a state file;
- mutes the game's own audio sessions, so test runs are silent. Other programs are not affected.

Console command `testharness` prints the state.

## Virtual pad and held keys

A scripted controller and held keys, with no driver (no ViGEmBus) and no admin. D2R 93847 polls `XInputGetState` about
100 times a second (it loads `XINPUT9_1_0.dll` at start, `XInput1_4.dll` a few seconds later), so the plugin swaps that
export, `XInputGetStateEx` (ordinal 100), `XInputGetCapabilities`, `XInputSetState` and `XInputGetKeystroke` in the
same import-table scan it uses for the cursor. The scan covers every DLL under the game folder, plugins included. Exports are found by name in every loaded XInput DLL, never by address.
Held keys answer `GetAsyncKeyState` and `GetKeyState`, which is how core-ui reads Ctrl.

The pad needs `d2r-testharness.txt` (game_ctl writes it at every start); the plugin then polls the pad file every 20 ms.
The pad is connected exactly while `d2r-testharness-pad.txt` exists next to the DLL, and the plugin deletes a leftover
pad file when it loads, so a new run never starts with a stale pad or held keys. With no pad file the real XInput answers.

```powershell
$env:MODKIT_TESTING_CONFIG = "C:\path\to\modkit-testing.toml"      # --slot N reads game.slots_dir from it
py -3 tools/pad.py --slot 3 reset                              # connect an idle pad (the game switches to controller UI)
py -3 tools/pad.py --slot 3 press A [200ms]                    # tap; also UP DOWN LEFT RIGHT START BACK LS RS LB RB X Y B GUIDE LT RT
py -3 tools/pad.py --slot 3 hold LB / release LB|all           # keep a button down
py -3 tools/pad.py --slot 3 stick L 0.0 1.0 500ms              # left stick x y in -1..1 (y up), for 500 ms, then centred; omit the time to hold
py -3 tools/pad.py --slot 3 key hold ctrl / key release ctrl|all   # held keys: ctrl shift alt space tab esc, letters, f1..f24, vk<N>
py -3 tools/pad.py --slot 3 status | off                       # `off` removes the file: the pad is gone, the real XInput answers again
```

`--plugins DIR` replaces `--slot`. Console command `testharness` prints the pad state and how often the game called each
XInput function; the plugin log lists input-related modules as they load. Tests: `py -3 -m unittest tests.test_pad`.

Last device wins: while the harness cursor is active (after any `game_ctl click`), D2R's controller menus ignore the pad,
because the pinned virtual cursor keeps hover focus. So when the pad file changes after the last cursor or button change in
the harness block, the background game reads its own controller cursor. It starts outside the client until the game
positions it. The next virtual mouse action takes over without a `release`. Disconnecting the pad clears its point.
`XInputGetKeystroke` stays empty because D2R's menus do not read it.

With the harness on, only the game image gets the two additional USER32 swaps. While the game is in the background,
`SetCursorPos` leaves the desktop alone and `SetCapture` takes no mouse capture. This also covers transitions before
the first click and after disconnect. A foreground game uses Windows for both calls only when the virtual mouse
is inactive and the scripted pad is disconnected. Run `testharness` to log counts
of blocked requests. To check in an offline slot, open inventory with START, switch to skills with RT and move between
tooltips with the D-pad. Verify that another app keeps focus and mouse control, then test a virtual click, I, and pad off.

Open the inventory with START (BACK is the automap, Y a skill slot). Empty grid cells show no highlight, so read the footer
hints and tooltips to see where focus is.

Limits: a mouse move or click makes the game fall back to the mouse UI (send pad input after it); held keys answer only the key-state queries, not `WM_KEYDOWN`, so they suit modifiers; rumble is dropped; only
pad 0 exists; `GetAsyncKeyState`'s low bit (pressed since the last call) is never set, and a press shorter than ~20 ms
can be missed. The caller must hold the slot lock, as for every other harness command (`pad.py` does not check it).

## Build

```powershell
git clone --recurse-submodules <this repository>
powershell -ExecutionPolicy Bypass -File build.ps1
cmake --build build --config Release --target test_background_cursor
build\Release\test_background_cursor.exe
python -B -m unittest discover -s tests
```

The output is `build\Release\test-harness.dll`. Copy it to `<slot>\d2rloader\plugins\`.

## Slot config

The slot's `modkit-testing.toml` keeps the protocol's default numbers and sets these names:

```toml
[mod]
plugins_subdir = "../../d2rloader/plugins"
plugin_dlls = ["test-harness.dll"]

[harness]
shm_name = "Local\\d2r-testharness-block-{pid}"
word_file = "d2r-testharness.txt"
console_file = "d2r-testharness-console.txt"
```

A slot needs a mod for its own save folder: without one the game writes to the player's real saves. An empty mod is
enough: `mods\<Name>\<Name>.mpq\modinfo.json` with `name` and `savepath`, and `default_mod = "<Name>"` in the slot's
`d2rloader.toml`.

A fresh slot opens on the calibration screens. Add `"First Time": 1`, `"Tutorial": 1` and `"Master Volume": 0` to
`Settings.json` in the slot's save folder once.
