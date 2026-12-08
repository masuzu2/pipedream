# PipeDream 🎬

<p align="center"><img src="resources/logo256.png" width="160" alt="PipeDream logo"></p>

A floating picture-in-picture window for watching YouTube — or **any window** —
on a single monitor **while gaming**, without your mouse or keyboard ever leaving
the game. The small window is just a live "mirror" of the window you pick
(Windows DWM Thumbnail) — it never injects or hooks into other processes, so it's
anticheat-safe.

> The game must run in **Borderless Windowed** mode (not Exclusive Fullscreen)
> for the overlay to float on top.

## Install

Grab **`PipeDream-Setup-1.2.0.exe`** from [Releases](https://github.com/masuzu2/pipedream/releases) —
installs to `%LOCALAPPDATA%\PipeDream` (no admin needed), adds a Start Menu shortcut
and an optional desktop icon. A portable `pipedream.exe` is also attached to each release.

## How to use

1. Open a YouTube clip in Chrome (or any app you want to watch).
2. Run `pipedream.exe` — on first launch a window picker opens automatically.
   Type to search, click to pick.
3. Start gaming — the overlay floats on top of the game; clicks pass straight
   through it into the game, your mouse can never get "stuck" in it.
4. Next launch: PipeDream remembers which window you picked and attaches to it
   automatically.

## Hotkeys (editable in the config file)

| Keys | Action |
|---|---|
| `Ctrl+Alt+P` | Pick / change the source window |
| `Ctrl+Alt+B` | Show / hide the overlay |
| `Ctrl+Alt+M` | **Move mode** — drag the whole window (frees your mouse from the game); drop it and you're done |
| `Ctrl+Alt+Space` | Play / pause the clip (media key) |
| `Ctrl+Alt+[` / `]` | Opacity −/+ 10% |
| *(in move mode)* scroll wheel | Opacity ±5% |

With a free cursor you can also drag by the top 26px band · bottom-right corner
resizes. Tray icon: left-click = window picker · right-click = menu (includes
"Start with Windows").

## Build from source

Requires Visual Studio 2022 (BuildTools + CMake):

```bat
cmake -S . -B build -A x64
cmake --build build --config Release
:: produces build\Release\pipedream.exe  (unit tests: build\Release\pipedream_tests.exe)
```

## Limitations

- The source window must stay open (minimizing it freezes the picture) —
  hiding it behind the game is fine.
- The overlay is a mirror: you can't click inside it. Use the media keys to
  control playback instead.
- Position, size, opacity and the picked window are remembered automatically in
  `%APPDATA%\PipeDream\config.txt`.
