# FastMines

Fast Minesweeper for Windows: one ~390 KB `.exe`, no installer, no runtime, no dependencies.
Швидкий сапер для Windows: один `.exe` на ~390 КБ без інсталятора, рантаймів і залежностей.

**[English](#english) · [Українська](#українська)**

![Classic](docs/classic.png) ![Parry](docs/parry.png)

![Endless](docs/endless.png)

## English

### Features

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
- **Discord activity**: shows mode, difficulty, level and game time.
- **Ukrainian and English** interface, switched in Settings (O) or in the game menu.
- **Portable**: saves go to `save\` next to the exe.

### Download

Get `FastMines.exe` from the [Releases](../../releases) page and run it. Windows 10/11, x64.

### Controls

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

### Discord activity

Works out of the box. While the Discord app is running, your profile shows the mode, difficulty, level and game time. You can turn it off in Settings (O).

The game talks to the Discord app through its local pipe on a background thread: no SDK, no DLL, no network code. If Discord is closed, nothing happens.

To show a fork under its own name and icon, create an application at <https://discord.com/developers/applications>. Under **Rich Presence → Art Assets**, upload [`docs/logo.png`](docs/logo.png) with the name `logo`. Then put the **Application ID** into `DISCORD_APP_ID` in [`src/discord.h`](src/discord.h), or add `discord.id=YOUR_ID` to `save\app.ini`.

### Build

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

### Source layout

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

## Українська

### Можливості

- **Класичні поля**: легко 9×9/10, середньо 16×16/40, складно 30×16/99, свій розмір до 100×60.
- **Режими**:

  | Клавіша | Режим | Відкривається | Суть |
  |---|---|---|---|
  | F5 | Класика | — | Звичайний сапер |
  | F6 | Парирування | рівень 2 | Міна, на яку натрапив, летить на тебе. Відбий вчасно, і вона підірве 8 сусідніх клітинок |
  | F7 | Втеча | рівень 4 | Після половини поля вмикається сирена й відлік |
  | F8 | Ultrakill | магазин, рівень 2 | Безліміт парирувань із перезарядкою 1 с, міни летять швидше |
  | F9 | Нескінченний | рівень 1 | Безкінечне поле із секторів 8×8, див. нижче |
- **Нескінченний режим**: колесо змінює масштаб, WASD або затиснута середня кнопка рухають камеру. Кожен розв'язаний сектор одразу дає монети й досвід. Міна блокує лише свій сектор: розв'яжи сусідній або розблокуй за 25 монет. Парирування купуються за монети.
- **Прогрес**: досвід, рівні, монети, магазин (теми, звуки смерті, музика, ефекти парирування, особливе), статистика й рекорди, кілька профілів.
- **Музик бокс**: 6 вбудованих синтезованих треків, свої треки (mp3, ogg, wav, flac, m4a, wma, mid), плейлисти, перемішування, повтор.
- **Налаштування під себе**: редактор тем, свої звуки та гіфки для парирування й смерті, плавність відкриття клітинок, масштаб 50–300%, повний екран.
- **Ймовірності мін** (H): точний розв'язувач показує шанс міни на кожній клітинці (нагороди ×0,3).
- **Активність у Discord**: режим, складність, рівень і час гри.
- **Українська та англійська** мови інтерфейсу, перемикаються в налаштуваннях (O) або в меню гри.
- **Портативність**: збереження лежать у `save\` поруч з exe.

### Завантаження

Завантаж `FastMines.exe` зі сторінки [Releases](../../releases) і запусти. Windows 10/11, x64.

### Керування

| Клавіша | Дія |
|---|---|
| ЛКМ / ПКМ | Відкрити клітинку / прапорець |
| СКМ, ЛКМ+ПКМ | Відкрити сусідів цифри |
| Пробіл | Прапорець під курсором або сусіди цифри |
| ПКМ, Пробіл, F | Відбити міну, що летить |
| F2, R | Нова гра |
| 1–4 | Легко, середньо, складно, свій розмір |
| F5–F9 | Режими |
| Колесо, Q/E · WASD, стрілки | Нескінченний: масштаб · камера |
| H | Ймовірності мін |
| M · Ctrl+M | Музик бокс · пауза музики |
| B · T · P · O | Магазин · статистика · профілі · налаштування |
| S | Гучність звуків |
| Ctrl+колесо, +/−, Ctrl+0 | Масштаб інтерфейсу |
| F11, Alt+Enter | Повний екран |
| F1 | Усе керування |

### Активність у Discord

Працює одразу. Поки застосунок Discord запущений, у профілі видно режим, складність, рівень і час гри. Вимикається в налаштуваннях (O).

Гра спілкується із застосунком Discord через його локальний канал у фоновому потоці: без SDK, DLL і мережевого коду. Якщо Discord закритий, нічого не відбувається.

Щоб форк показувався у Discord під своєю назвою та іконкою, створи застосунок на <https://discord.com/developers/applications>. У розділі **Rich Presence → Art Assets** завантаж [`docs/logo.png`](docs/logo.png) з назвою `logo`. Потім встав його **Application ID** у `DISCORD_APP_ID` у [`src/discord.h`](src/discord.h) або допиши `discord.id=ТВІЙ_ID` у `save\app.ini`.

### Збирання

Потрібен [MSYS2](https://www.msys2.org/) з компілятором UCRT64:

```sh
pacman -S mingw-w64-ucrt-x86_64-gcc
```

Далі, з `C:\msys64\ucrt64\bin` у `PATH`, запусти `build.bat` (або `./build.sh` в оболонці MSYS2). Вийде `FastMines.exe`.

Гра збирається без C-рантайму (`-nostdlib`), одним юніті-білдом із `src/main.cpp`.

Тести (логіка гри, розв'язувач, нескінченний режим, бенчмарки):

```sh
g++ -std=c++17 -O2 -DMINES_TEST src/main.cpp -o test.exe -lgdi32 -luser32 -ladvapi32 -lwinmm
./test.exe
```

GitHub Actions збирає exe і проганяє тести на кожен push. Тег `v*` публікує реліз з exe.

### Структура коду

| Файл | Що там |
|---|---|
| `main.cpp` | Точка входу юніті-білда |
| `logic.h`, `solver.h` | Поле, правила, таймінг парирування, точний розв'язувач ймовірностей |
| `infinite.h`, `infview.h` | Нескінченний режим: світ із секторів, збереження, камера й малювання |
| `render.h`, `gfx.h`, `fx.h`, `layout.h` | Кеш клітинок, згладжене малювання, ефекти, розкладка вікна |
| `panel.h`, `dialogs.h`, `app.h` | Магазин, статистика, налаштування, довідка, діалоги, віконна процедура |
| `audio.h`, `music.h`, `media.h`, `vorbis.h` | Синтез звуків і музики, відтворення файлів, Media Foundation, декодер Ogg Vorbis |
| `gif.h` | Свої гіфки через WIC |
| `discord.h` | Активність у Discord через локальний канал |
| `store.h`, `progress.h`, `theme.h` | Збереження, рівні й магазин, теми |
| `test.h` | Тести (`-DMINES_TEST`) |

## License · Ліцензія

[MIT](LICENSE).

FastMines is not affiliated with ULTRAKILL or its authors. The Ultrakill mode is a fan nod to that game; all graphics and sounds in FastMines are original.

FastMines не пов'язаний з ULTRAKILL чи його авторами. Режим Ultrakill — фанатська відсилка до цієї гри, а вся графіка і звуки FastMines оригінальні.
