---
title: Built-in tutorials
---

# Built-in tutorials

A tutorial for each project type that a beginner goes through in the real window, as the code on `main` is built (#139). It implements
R-APP-021 (the tutorial engine) and R-APP-022 (the four tutorials) on SCR-HELP-04, SCR-SHELL-01.E10 and FL-HELP-02, as part of A-HELP-1.

## The four tutorials

| File in `data/tutorials` | Type | Steps | Ends with |
|---|---|---|---|
| `phone-stand.json` | 3D print, mm | 8 | A file for the printer |
| `shelf.json` | Woodworking, inches | 7 | The plan of the two boards as a PDF |
| `esp32-case.json` | Electronics with the tool set 3D print, mm | 8 | A file for the printer |
| `drilled-bracket.json` | Machining, inches | 9 | A drawing as a PDF |

They use only tools that are built. That is why the case has no lid and no circuit board in it, and why the shelf is two boards that lie
against each other without a joint. The sizes are examples made up for the tutorials; the case says so and asks to measure the board first.

## How a step works

```mermaid
flowchart TD
  file["data/tutorials/*.json"] --> core["src/core/tutorials.cpp<br/><small>reads, checks, and answers the view tutorial</small>"]
  model["The project"] --> core
  core --> mode["TutorialMode<br/><small>asks after every change</small>"]
  mode --> controls["TutorialControls<br/><small>which action is next, and where its control is</small>"]
  controls --> panel["TutorialPanel<br/><small>the words and the buttons</small>"]
  controls --> pointer["TutorialPointer<br/><small>ring, arrow and hand</small>"]
```

A tutorial is data, no step is code. A step has:

| Field | What it holds |
|---|---|
| `text`, `why` | What is made in this step, and the reason |
| `do` | The actions, one at a time: the text, the `control` to point at, the tool it belongs to (`using`), and where to click or what to type |
| `until` | Conditions on the model: a feature with these values, a rectangle of a size, holes, a sheet, a file that was written. `as` gives what was found a name for later steps |
| `commands` | What Skip step does, in one undo step |

- **A step is done when its conditions hold,** whatever way the member took, and open again when they no longer do. The conditions look at the
  model and never at clicks. When a feature is there with another size, `fix` says which command puts it right.
- **The next action is worked out from what is open in the window,** not remembered. A member who closes the tool or goes to another tab gets
  the way back as the next action.
- **Unknown names are refused.** `read_tutorial()` refuses a control or condition it does not know, with the number of the step
  (R-APP-021 C7). A test compares the names of the core with those the window can find.
- **Words** go through the translations: `cmake/HackCADData.cmake` writes the texts of the files into a header for the translation tools, and a
  test looks for each of them in `translations/hackcad_en.ts`.

## In the window

- The panel lies above the properties. In a narrow window, or with large letters, the properties are folded away and the panel lies over the
  view instead: the name and the count stand beside the words, the buttons are in one row, and where there is still too little room the words can be
  scrolled. The step, the action and the buttons stay in sight.
- The ring has an arrow beside it and the text names the control, so nothing is told by colour alone. A hidden panel or tab is opened first.
  The ring moves with its control at once, also when the window or the size of the letters changes.
- **Show me** moves a drawn hand to the places and shows the keys. It clicks nothing.
- **Skip step** does the step; **Back** only looks at the step before; **Undo to the last step** appears when something beside the step was
  changed. **Leave tutorial** asks nothing.
- `Ctrl+J` (`Cmd+J` on a Mac) puts the keyboard on the marked control. Screen readers are told each new step.

A tutorial always gets a new project with a file of its own, beside the other projects of the member. How far one is, and which file belongs to
it, is kept in the settings at every step. The start screen then says "Continue · 2 of 8", with "Start again" beside it. When the file is gone the
tutorial begins anew. Opening another project ends the tutorial and keeps the place.

| File | What it does |
|---|---|
| `src/core/tutorials.h` | Reads the files; `progress_of()`; the views `tutorials` and `tutorial` |
| `src/shell/tutorial_mode.h` | The tutorial that is going on: steps, undo, skip, keeping the place |
| `src/shell/tutorial_controls.h` | Finds the controls by name, and the next action |
| `src/shell/tutorial_pointer.h` | Ring, arrow and hand |
| `src/shell/tutorial_panel.h` | The panel |
| `src/shell/tutorial_start.h`, `tutorial_offer.h` | The card of the start screen, and Help ▸ Tutorials |

## Adding or changing one

1. Change or add a file in `data/tutorials`. The build takes it in by itself.
2. A new control needs its name in `tutorial_controls()` and its place in `tutorial_controls.cpp`; a new condition goes into `tutorials.cpp`.
3. Build `hackcad_translations`, so that the texts can be translated.
4. Run `tutorials.*` and `tutorials_test`. The second one plays every tutorial with the mouse and the keys on the real controls.

| Test | What it checks |
|---|---|
| `tutorials.*` in `tests/core/tutorials_test.cpp` | The files, faulty files, conditions that come true and false again, the commands of each step, and the texts in the translations |
| `tutorials_test` | Each tutorial played from start to end as its texts say; leaving, going on, undo, skip, Show me; own work untouched; a small window with letters of twice the size |
| `screens_test` | SCR-HELP-04 and SCR-SHELL-01 at every scale and in every theme |

## Three faults that the tutorials found

- Pushing a face that stands within another one could end the program. It is refused now: "The faces around it cannot follow it."
- A change to the model while the view was turning by itself, as after a sketch, stopped the view half way. It arrives now.
- The Print tab could not be seen when a 3D print project was opened in a window that already stood open: the row of tabs did not ask for its room. It has it at once now.

## Rough edges that the tutorials found

Eight more, each with a test since #424:

| What was in the way | As it is now |
|---|---|
| A sketch on a face did not catch the corners of the body | It does, exactly, and stays linked: [What a sketch catches of the body](projected-edges.md#what-a-sketch-catches-of-the-body) |
| The step just made stays selected, and that hid Hole and Extrude | It stays selected, because Delete, hiding and patterns start from it. The toolbar offers these tools for a selected body or step now, and they ask for the face |
| A typed minus did not choose Cut | It does, as dragging into the body did. An operation chosen in the list stays |
| A double-click on a step left the history rolled back | The bar stays where it was. Back to latest goes to the end from anywhere |
| Shell, and a step opened again, did not take the keyboard | Every model tool puts it in its first field, unless something else is being typed in. It was so only in windows of 1440 px and wider |
| Narrow faces were hard to pick | The middle third of a face is always the face: [Narrow faces](viewport.md#narrow-faces) |
| A tool stays open until the rebuild ends | Right as it is: a step that cannot be built is taken back, and its settings must still be there. After 300 ms the panel says "Building the step…" |
| The arrow could lie over the first line of the panel | It keeps off the panel, unless the marked control is in it |

## Known limits

- **R-APP-022 C5:** nobody has measured the 10 minutes with a first-time member.
- The texts are in English only, as those of the rest of the program.
- Editing a step from the history needs a double-click. A single click rolls the history back on purpose, and it stays there until Roll to end; the tutorial then says what to press.
