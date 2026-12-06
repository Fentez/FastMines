# FastMines

Fast Minesweeper for Windows: one ~390 KB `.exe`, no installer, no runtime, no dependencies.
Ukrainian and English interface.

**English** · [Українська](README.uk.md)

![Classic](docs/classic.png) ![Parry](docs/parry.png)

## Features

- **Classic boards**: Easy 9×9/10, Medium 16×16/40, Hard 30×16/99, custom up to 100×60.
- **Modes**:

  | Key | Mode | Unlock | What it is |
  |---|---|---|---|
  | F5 | Classic | — | Regular Minesweeper |
  | F6 | Parry | level 2 | A mine you step on flies at you. Hit it back in time and it blows up its 8 neighbours |
  | F7 | Escape | level 4 | After half the board a siren starts a countdown |
  | F8 | Ultrakill | shop, level 2 | Unlimited parries with a 1 s cooldown, faster mines |
  | F9 | Endless | level 1 | Infinite board of 8×8 sectors, see below |
- **Endless mode**: zoom with the wheel, move with WASD or middle-drag. Every solved sector pays coins and XP right away. A mine locks only its own sector: solve a neighbour or unlock it for 25 coins. Parries are bought for coins.
- **Progress**: XP, levels, coins, a shop (themes, death sounds, music, parry effects, extras), stats and records, several profiles.
- **Music box**: 6 built-in synthesized tracks, your own tracks (mp3, ogg, wav, flac, m4a, wma, mid), playlists, shuffle, repeat.
- **Customization**: theme editor, your own parry/death sounds and GIFs, reveal-animation smoothness, UI scale 50–300%, fullscreen.
- **Mine probabilities** (H): an exact solver shows the chance of a mine on every cell (rewards ×0.3).
- **Discord activity** (optional): shows mode, difficulty and game time.
- **Portable**: saves go to `save\` next to the exe.

![Endless](docs/endless.png)

## Download

Get `FastMines.exe` from the [Releases](../../releases) page and run it. Windows 10/11, x64.

## Controls

| Key | Action |
|---|---|
| LMB / RMB | Open a cell / flag |
| MMB, LMB+RMB | Open the neighbours of a number |
| Space | Flag the cell under the cursor, or open the neighbours of a number |
| RMB, Space, F | Parry a flying mine |
| F2, R | New game |
| 1–4 | Easy, Medium, Hard, custom size |
| F5–F9 | Modes |
| Wheel, Q/E · WASD, arrows | Endless: zoom · move the camera |
| H | Mine probabilities |
| M · Ctrl+M | Music box · pause music |
| B · T · P · O | Shop · stats · profiles · settings |
| S | Sound volume |
| Ctrl+wheel, +/−, Ctrl+0 | UI scale |
| F11, Alt+Enter | Fullscreen |
| F1 | All controls |

The language is switched in Settings (O) or in the game menu.

## Discord activity

Discord shows a game only for a registered Discord application, so it needs a one-time setup:

1. Open <https://discord.com/developers/applications> → **New Application**. Its name is what Discord shows after "Playing", for example `FastMines`.
2. Copy the **Application ID**.
3. **Rich Presence → Art Assets**: upload [`docs/logo.png`](docs/logo.png) with the name `logo`.
4. Put the ID into `DISCORD_APP_ID` in [`src/discord.h`](src/discord.h) and rebuild. Without rebuilding, you can add `discord.id=YOUR_ID` to `save\app.ini` instead.

The game talks to the Discord app through its local pipe on a background thread: no SDK, no DLL, no network code. If Discord is closed, nothing happens. It can be turned off in Settings.

## Build

Needs [MSYS2](https://www.msys2.org/) with the UCRT64 compiler:

```sh
pacman -S mingw-w64-ucrt-x86_64-gcc
```

Then, with `C:\msys64\ucrt64\bin` in `PATH`, run `build.bat` (or `./build.sh` in the MSYS2 shell). The result is `FastMines.exe`.

The game is built without the C runtime (`-nostdlib`), as one unity build from `src/main.cpp`.

Tests (game logic, solver, endless mode, benchmarks):

```sh
g++ -std=c++17 -O2 -DMINES_TEST src/main.cpp -o test.exe -lgdi32 -luser32 -ladvapi32 -lwinmm
./test.exe
```

GitHub Actions builds the exe and runs the tests on every push. Pushing a `v*` tag publishes a release with the exe.

## Source layout

| File | Contents |
|---|---|
| `main.cpp` | Unity build entry |
| `logic.h`, `solver.h` | Board, rules, parry timing, exact mine-probability solver |
| `infinite.h`, `infview.h` | Endless mode: sector world, saving, camera and rendering |
| `render.h`, `gfx.h`, `fx.h`, `layout.h` | Tile cache, anti-aliased drawing, effects, window layout |
| `panel.h`, `dialogs.h`, `app.h` | Shop, stats, settings, help, dialogs, window procedure |
| `audio.h`, `music.h`, `media.h`, `vorbis.h` | Synthesized sounds and music, file playback, Media Foundation, Ogg Vorbis decoder |
| `gif.h` | Custom GIF loading via WIC |
| `discord.h` | Discord activity over the local IPC pipe |
| `store.h`, `progress.h`, `theme.h` | Saves, levels and shop, themes |
| `test.h` | Test suite (`-DMINES_TEST`) |

## Authors

- **Fentez**: author, game design, testing
- **Claude** (Anthropic): co-author of the code

## License

[MIT](LICENSE).

FastMines is not affiliated with ULTRAKILL or its authors. The Ultrakill mode is a fan nod to that game, and all graphics and sounds in FastMines are original.
