---
title: Screens and mockups
---

# Screens and mockups

How the app gets its look, and how a test keeps each screen in step with its design. It realizes part of A-UI-1 and A-TEST-1
and implements R-APP-915.

## From a clause to a check

```mermaid
flowchart TD
  design["screen.md and mockup<br/><small>docs branch</small>"] -->|tools/screen_clauses.py| copy["clauses.json<br/><small>copy of the E clauses</small>"]
  list["built.json<br/><small>written by hand: what is built</small>"] --> check
  copy --> check["checkScreen()"]
  window["The window, opened by the file of its screen"] -->|"object names such as SCR-SHELL-02.E13"| check
  check --> fail["Fails, naming screen and clause"]
  check --> report["report.txt<br/><small>built, not built yet, not checked</small>"]
  window --> picture["SCR-SHELL-02.png"]
```

| File | What it does |
|---|---|
| `src/shell/theme.h` | `followAppearance()` for the app, `useTheme()` for one theme: the Fusion style and the light, dark or high-contrast palette |
| `src/shell/screen_part.h` | `nameScreenPart()` gives a control its clause's name and the name that screen readers say |
| `tests/shell/screens/built.json` | The clauses that are built, per screen |
| `tests/shell/screens/clauses.json` | The copy of the design. Never edit it; the script writes it |
| `tests/shell/screen_check.h` | `readScreens()`, `checkScreen()` and `takePicture()` |
| `tests/shell/screen_states.h` | `ScreenRegistration` and `ScreenSetup`; `openScreen()` opens a registered screen in a state it knows, with content like the mockup's |
| `tests/shell/screens/<screen>.cpp` | One file per screen (or per group that shares its set-up): a static `ScreenRegistration` with the states, whether it shows the model, and the function that opens it |
| `tests/shell/screens_test.cpp` | Checks every screen and takes its picture; also tests the check itself. Has no list of screens or states |
| `tests/shell/appearance_test.cpp` | Looks at every screen at each [interface scale](window.md#interface-scale) and in high contrast, with pictures |
| `tests/shell/idle_test.cpp` | Leaves every screen alone in every state, as opened, and in another theme at another scale: within 10 s come 200 ms in which nothing is painted, laid out or given other colours. Counts events, not processor time (#303) |
| `tools/screen_clauses.py` | Copies the clauses, or with `--check` compares them |

## Building a screen, or a part of one

1. Read the screen's `screen.md` and look at its `mockup.mockitdown`, drawn on this site. Where they differ, the clause counts and the
   mockup is corrected. Badges, captions, captioned panels and example content are not part of the app.
2. Give the control or container of each E clause its name:
   `nameScreenPart(*menuBar(), QLatin1StringView("SCR-SHELL-02.E13"), tr("Menu bar"))`. A control has one name. When the clauses of two
   screens describe the same thing, put one in the other: the container for the main window, the content for the detailed screen.
3. Add the clause to `built.json`, for a new screen also the screen, and run `python3 tools/screen_clauses.py`.
4. For a new screen, add one file, `tests/shell/screens/<screen>.cpp`; for a new state, add it to the file of its screen. Nothing else
   changes: not `screens_test.cpp`, `appearance_test.cpp` or `idle_test.cpp`, not `CMakeLists.txt`, which finds the files by itself. The file is:

   ```cpp
   #include "screen_states.h"

   namespace {
   using Qt::StringLiterals::operator""_s;

   void open(Opened &opened, const QString &state) { /* fill in opened.window, with content like the mockup's */ }

   const ScreenRegistration registration([] {
       ScreenSetup screen;
       screen.id = u"SCR-X-01"_s;
       screen.states = QStringList{u"nothing"_s};   // those open() knows besides the state of the mockup
       screen.needsGraphics = true;                 // only when it shows the model
       screen.pictureStates = screen.states;        // states that no clause has a control in, to be pictured all the same
       screen.open = open;
       return screen;
   }());
   } // namespace
   ```

   `statePrefixes` takes every state that begins so, `keepsRebuiltTimer` leaves the 'Rebuilt in' note of the status bar showing, and
   `morePictures` adds pictures that no clause describes. A screen of the design with no file fails `screens_test` ("no file in
   screens/ registers how to open it"); a file for a screen that is not in `built.json`, or twice for one, fails it too.
5. Run `ctest` (the screens alone: `-R 'shell.screens_test'`), then put the picture from `build/<preset>/screens/` beside the mockup. The check cannot see order, place, size or kind.

## What built.json can say

`{"SCR-SHELL-02": {"E13": {}, "E2": {"except": {"3D print ▾": "example"}}}}`

| Option | Meaning |
|---|---|
| none | Every text in quotation marks in the clause has to be in the control |
| `except` | Quoted texts that are not fixed wording, or not built yet, each with the reason. The report lists them |
| `words` | Wording that the clause gives without quotation marks. It has to be in the clause |
| `in` | The label of the element whose control has this one in it, such as a line in the rows of a list |
| `state` | The element exists only in this state, such as `"panel closed"`. It is looked for there and nowhere else |

Rules that are easy to run into:

- Wording has to be the whole text of a control, with the same capitals. A colon at the end and the `&` of a shortcut letter do not
  count; `‹name›` stands for any text.
- The words come from labels, buttons, group titles, placeholders (also of a text box of several lines), choices, tabs and menus. A field
  also says what every visible label whose buddy it is says, so "Title" and its field are one element. A label with a link says its
  text, not its HTML. A list, a tree or a dock title needs a line in `addWords()` first; until then its words count as missing.
- A control that is hidden, exists twice, or has a clause's name without being listed fails.
- An element missing from the mockup fails until `state` is given. Today that concerns SCR-SHELL-07.E6, SCR-SHELL-09.E4 and
  SCR-LIB-02.E9. The script finds these by itself, also through the shared parts in `design/mockups/`.
- A clause without quoted text is reported as "no fixed wording to check".
- When a clause of a listed screen changes in the design, the test `screen_clauses` fails until the script is run again. It is skipped
  where the docs worktree is missing, as on GitHub.

## Pictures

A window is taken at 1440 × 900 without its title bar, a dialog or panel at its natural size, in the light theme at scale 1. The test
writes them to `screens/` in the build folder, with a `report ….txt` from each [part of the test](build.md#tests-side-by-side) (`report.txt` when the program is started by itself); GitHub offers them as `screens-<preset>` for 14 days. They show the menu
bar in the window on macOS too, because there is no system menu bar without a display.

`appearance_test` adds each screen at 125 %, 150 % and 200 %, such as `SCR-SHELL-02 at 200 %.png`, and in high contrast. The test screen is 1280 × 800 there, the
smallest that the app is for (`tests/shell/screens/smallest_screen.json`). The name of this file goes to Qt's offscreen platform without a folder, because a colon in a
Windows path would end it.

Pictures need a font. On Linux `fonts-dejavu-core` is installed for this, on Windows `QT_QPA_FONTDIR` points to the system's fonts, and
`picturesShowLetters` fails when all letters look the same.

Some screens have a second picture in another state, such as `SCR-SKETCH-01 face lost.png`. It is for people; only the first is compared with the design.

## Colours

The palettes follow the colours of the mockups. The selection colour is darker, `#2a7cb0` instead of `#308cc6`, because
white text on the latter has a contrast of only 3.7:1. Every pair of text and ground has at least 4.5:1, which a test measures; greyed-out
text is measured in high contrast only.

The edges of boxes and fields have at least 3:1 in every theme ([Outlines](window.md#outlines)).

High contrast is light text on black with white lines, and yellow for what is selected, which is also marked by its outline, its check mark or its bar.

A new palette reaches open windows only while the event loop runs. A test that changes the theme opens its window afterwards.

## Known limits

- **Not every element.** `built.json` lists them. The [window](window.md) is there with all its regions, but many are
  still empty. SCR-SHELL-03 is drawn with a tool that no issue has built yet; the test builds a stand-in.
- The screens with the 3D view are not checked on a computer without a graphics device; the report says so. Their picture shows two boards
  instead of the mockup's model, which no command can make yet.
- The mockup of SCR-SHELL-06 shows the bottom view of a plate with a slot. The state `bottom view` of the check has two boards instead.
- Greyed-out words that Qt draws, such as those of a disabled button, have less than 4.5:1 in the light and the dark theme.
- The states preview and error of a face have no look yet, because nothing shows them (R-APP-026.C5).
- The change of theme is tested only on a computer with a display.
- Pictures are for people. Comparing them with earlier ones comes with R-APP-907.
- **Queued:** `appearance_test` uses a second window without checking that it opened (#359).

## How the registrations get into the tests

The files of `tests/shell/screens/` are an object library (`hackcad_screens`, with `screen_check.cpp` and `screen_states.cpp`), and
the objects themselves are linked into `screens_test`, `appearance_test` and `idle_test`. A static library would let the linker drop a file that
nothing refers to, on any system; objects are never dropped. The registry is a static inside a function, so which file registers
first does not matter, and nothing is read from it before `main()`. CMake lists the folder with `CONFIGURE_DEPENDS`, so a new file is
found by the next build without a change of any list.

