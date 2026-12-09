# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project

NTU Love Map (台大心動座標): a C++ console text dating-adventure game, a final project for an intro programming course (程式設計 115-1). It is built by a team of four students, most of whom are beginners. All user-facing text, comments, docs and commit messages are in Traditional Chinese, so keep that convention. Commit messages are short Chinese summaries. See git log for examples.

The codebase is deliberately kept within course scope. Graders check that it uses at least three of these C++ features: Inheritance, Polymorphism, File I/O, Exception Handling, Operator Overloading and Template. Each must sit where it is "appropriate, reasonable, and necessary". Prefer simple, teachable constructs, such as `vector`, raw pointers with explicit `delete`, and include guards, over modern idioms like smart pointers, `std::optional` or lambdas, unless there is a reason to use them. `docs/程式架構說明.md` explains every out-of-course construct already in use. If you add another one, add a row to its table.

## Build & run

There is no build system, test suite or linter. Compile every source together and run the binary **from the repo root**, because `data/` is loaded via the relative path `DATA_FOLDER = "data/"`:

```bash
g++ -std=c++17 src/*.cpp -o NTULoveMap && ./NTULoveMap
```

- The code must compile on both macOS (clang via `g++`) and Windows (MinGW-w64 / Dev-C++). Platform-specific code lives only in `src/ConsoleUI.cpp` behind `#ifdef _WIN32`.
- It should also still build with `-std=c++11` for old compilers.
- Editing files under `data/` needs no recompile.
- The game is interactive (it reads stdin and waits for Enter). To smoke-test it, pipe input such as `printf '名字\n1\n...' | ./NTULoveMap`. Expect `readLine()` to throw `runtime_error` at EOF. To verify a change, play through to an ending.

## Architecture

**Data-driven content.** All story text lives in `data/*.txt` (`intro`, `characters`, `locations`, `events`, `items`, `endings`). The format is one `key=value` per line. `#` lines are comments. `id=` starts a new record. A key repeated on several lines becomes a multi-line value. `DataLoader` parses each file into `DataRecord`s, and each class's constructor pulls its own fields from a record. A value equal to `待填入` (`PLACEHOLDER`) is displayed as `【待填入：file 第N筆的「key」】`, so missing content shows where it belongs. Every data file's header comment documents its fields. When you add a field, update that header too, because non-programmer teammates fill these files.

**Game flow (`Game`).** The `Game()` constructor loads all data files, then `checkData()` validates cross-references between them, such as an event's lead, location and reward IDs. Errors throw, and `main()` catches everything with `catch(const exception&)`. `run()` then walks six screens: `showIntro` → `chooseLead` → `prepareRoute` → loop over `showMainMenu`/`playEvent` → `showCompletion` → `showFinalLocation` → `showEnding`.
- Events unlock **in file order** within the chosen lead's route.
- An event's total score is added to affection, clamped to the range set in `Config.h`.
- Each chosen option's `score` adds to affection and its optional `fam` adds to familiarity.
- Before the ending, `WalkScene` shows a live screen. The heroine walks with ←/→ using sprites from `data/sprites/*.ppm`, loaded by `Sprite`, with the lead's image set by `sprite=` in `characters.txt`. Walking to the door gives BE. Walking to the lead gives HE only if affection is at least `he_threshold` and familiarity is at least `he_familiarity` (optional, default 0) in `endings.txt`, otherwise BE. The scene scales with the window size, from a 100×70 px base up to 140 px tall. `showFinalLocation` suggests fullscreen. With piped input or a window smaller than 106×43, it falls back to a 1/2 text choice, so smoke tests must answer one more `你的選擇：` prompt.
- "Play again" in `main()` builds a fresh `Game`. `Game` is non-copyable because it owns `new`'d `Event*`s.

**Polymorphism points.**
- `Character` is abstract (`showProfile()`). `Player` and `MaleLead` derive from it.
- `Event` is abstract (`play()`). The only subclass so far is `ChoiceEvent`, and `Game::createEvent()` picks the subclass from the record's `type=` field.
- The stable contract between `Event` and `Game` is two functions: `int play()` returns the score, and `getItemFlag()` says whether to award the reward item. Don't change what they mean. Add new event kinds as subclasses plus one branch in `createEvent()`. Extension notes are at the bottom of `src/Event.cpp`.

**ConsoleUI.** All output and input must go through the `ConsoleUI.h` functions (`printHeader`, `printText`, `printBox`, `readNumber`, and so on). Never use raw `cout`/`cin` in game code, for these reasons:
- Each print call is recorded in a `pageLog`. While waiting for input, `waitForLine()` polls the terminal size, and if it changes it redraws the whole page at the new width (responsive layout).
- Every line is pre-filled with the background color, then text is drawn over it. `wrapText()` wraps by display width: CJK is width 2, and English words are never split.
- `beginTwoColumns()`/`nextColumn()`/`endTwoColumns()` render two columns when the width is at least `TWO_COLUMN_MIN_WIDTH`, and one column otherwise.
- The theme and color switches (`THEME`, `USE_TRUE_COLOR`, `USE_COLOR`) are constants at the top of `ConsoleUI.cpp`.

**Constants.** Game-rule numbers live in `src/Config.h`, such as `MAX_SCENES`, `MAX_OPTIONS` and the affection bounds. Story-specific numbers, such as option scores, familiarity and the HE thresholds, live in `data/`.

## Team docs

- `README.md`: setup and run instructions for teammates, the flow table, and the course-skill mapping.
- `docs/分工與填寫說明.md`: who owns which files, how to fill data, and suggested independent extensions (`Affection` operator overloading, a `findIndexById` template, `SaveSystem`).
- `docs/程式架構說明.md`: class diagram, flow, and where each C++ skill is used, for the report and TA Q&A.

When changing behavior described in these docs, keep them in sync.
