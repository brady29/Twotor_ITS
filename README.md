# A Day at Novidia

A 2D study game for the **CIS\*4300 Human-Computer Interaction** final exam, written in C++17 with [raylib](https://www.raylib.com/).

You are a UX intern for one day at Novidia, a (fictional) GPU company run by Jensen H and his leather jacket. Every hour of the day is a level that covers one block of lectures. You walk a small office, talk to coworkers who teach the material, play a mini-game, and then beat a "Bad UI" monster in a Design Review by answering multiple-choice questions. The day ends at Jensen's Keynote: a full 30-question mock exam plus typed short answers.

All course content comes from the course study guide. All art is drawn in code and all sound is synthesized at startup; there are no downloaded assets.

## Build and run

You need **CMake 3.16+**, a **C++17 compiler** and **git**. raylib and nlohmann/json are downloaded automatically by CMake the first time you configure (needs internet once).

### Windows (Visual Studio 2019/2022 with the "Desktop development with C++" workload)

Open "x64 Native Tools Command Prompt for VS" (or any terminal where `cmake` works) in the repository folder:

```bat
cmake -B build
cmake --build build --config Release
build\novidia.exe
```

### macOS (Xcode command line tools + `brew install cmake`)

```sh
cmake -B build
cmake --build build
./build/novidia
```

### Linux (Ubuntu/Debian shown)

```sh
sudo apt install build-essential cmake git libasound2-dev libx11-dev libxrandr-dev libxi-dev \
     libxcursor-dev libxinerama-dev libgl1-mesa-dev libglu1-mesa-dev
cmake -B build
cmake --build build
./build/novidia
```

### No compiler handy?

Every push is built automatically for Windows, macOS and Linux. On GitHub, open the **Actions** tab, pick the latest green "build" run, and download the `novidia-Windows` (or macOS / Linux) artifact. Unzip it and run `novidia` from inside the folder; the `data/` folder must stay next to the executable.

### Browser build (optional)

With the [Emscripten SDK](https://emscripten.org/docs/getting_started/downloads.html) activated:

```sh
emcmake cmake -B build-web
cmake --build build-web
```

This writes `build-web/novidia.js` (game, WebAssembly and `data/` in one file) next to `build-web/index.html`. Serve that folder with any static web server and open `index.html`. In the browser, progress is kept in the browser's local storage instead of `save.json`.

The game finds its `data/` folder next to the executable, in a parent folder, or in the source folder it was built from, so you can run it from anywhere inside the repository.

## Soundtrack

The game only makes short effect sounds. Recommended while you play: put [this Spotify playlist](https://open.spotify.com/playlist/37i9dQZF1DX1SBMQfWoBV6) on in the background (press `M` on the title screen to open it).

## Controls

| Where | Keys |
|---|---|
| Menus | Arrow keys or mouse, `Enter` to select, `Esc` to go back |
| Office | `WASD` / arrows to walk (or click the floor), `E` to talk / use, `Esc` to pause |
| Quiz battles | `1`-`4` or click an answer (`Up`/`Down` + `Enter` also works), `Enter` to continue after the explanation |
| Sorting conveyor | Press the bin number, click a bin, or drag the card into it |
| Short answers (mock exam) | Type your answer, `Tab` (or `Ctrl+Enter`) to submit, then tick the rubric |
| Anywhere | `F11` toggles fullscreen; the 1280x720 view scales to any window size |

## What is in the game

- **Campus map** with 12 levels (8:00 to 7:00). Everything is unlocked from the start; the map shows the recommended order and your stars. The 1:00 to 6:00 levels (Lectures 12-18, the exam's focus) pay double XP.
- **Design Review boss battles.** Correct answers damage the boss and streaks multiply the damage. A wrong answer costs one of three hearts. The explanation is always shown after every answer, right or wrong.
- **Bug Backlog (spaced repetition).** Every question you miss is filed in the backlog. It comes back in your next quiz session, and again two sessions later, until you have answered it correctly twice.
- **Mini-games:** Sorting Conveyor rounds for every lesson, plus hands-on labs: Fitts Range, Hick Reaction, Deadline Dash, Heuristic Bug Hunt, Memory Lab, Perception Lab, Contrast Lab, Slip Test and Dark Pattern Spotter. All are also playable from the Mini-game Arcade.
- **Overtime:** endless mixed review, weighted toward your Bug Backlog and the questions you get wrong most.
- **Jensen's Keynote (final boss):** 30 mixed MCQs weighted to Lectures 12-18, scored out of 60, then two typed short answers with the model answer and a self-mark rubric (concept named, applied to the scenario, concrete fix).
- **Cram Sheet:** the key facts per lesson on one screen.

Questions marked **(answer key unconfirmed)** are ones where the study guide itself was not sure of the official answer. Treat those as discussion prompts, not facts.

## Editing the content (no recompiling)

Everything the game says is in `data/`:

| File | Contents |
|---|---|
| `data/questions.json` | Every multiple-choice question: `level`, `lecture`, `prompt`, `options`, `answer` (0-based index into `options`), `explanation`, `uncertain` |
| `data/story.json` | Levels, bosses, NPC dialogue, Jensen's interruptions |
| `data/minigames.json` | Sorting rounds, Deadline Dash cases, Bug Hunt problems |
| `data/short_answers.json` | Short-answer prompts and model answers for the mock exam |
| `data/cram.json` | Cram Sheet facts |

Edit a file, restart the game, done. Answer options are shuffled every time a question is shown. To check your edits without opening the window:

```sh
./build/novidia --validate
```

It prints the question count per lesson and any problems it finds.

Progress (stars, high scores, XP, Bug Backlog) is stored in `save.json` next to the `data/` folder. Delete it, or use Settings > Reset save, to start over.
