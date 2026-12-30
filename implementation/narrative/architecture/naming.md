---
title: Names of faces and edges
---

# Names of faces and edges

How a sketch, a projected edge and later a fillet or a joint finds "its" face again after the model was rebuilt. It realizes A-NAME-1 and implements
R-HIST-004 to R-HIST-007. Every step that makes or changes a body has to take part: [what a step supplies](#what-a-new-type-of-step-supplies).

Open CASCADE numbers the faces of a shape anew with every rebuild. A number is therefore never stored. A chosen part is stored by a **name**, which says how it was made, and a
**fingerprint**, which says what it looked like. Finding it again has one of three answers: *found*, *likely* or *lost*.

## What a name is made of

| Part | Name | Example |
|---|---|---|
| Face from a piece of an outline | step / piece / role | `extrude-1/line-3/side` |
| The two ends of an extrude | step / region / role | `extrude-1/region(line-1,line-2,line-3,line-4)/end` |
| Face made along an edge | step / (the edge) / role | `fillet-2/(extrude-1/line-2/side+extrude-1/line-3/side)/round` |
| Face made at a corner, where fillets meet | step / (the corner) / role | `fillet-2/(A+B+C)/corner` |
| Face of a copy | copying step / place of the copy / name before | `pattern-9/2,1/extrude-7/line-3/side` |
| Edge | its two faces, sorted | `extrude-1/line-2/side+extrude-1/line-3/side` |
| Corner | all faces that meet there, sorted | `A+B+C` |
| What is still equal after that | a number behind it, by place | `A+B#2` |

- **A face keeps its name** when a later step trims, extends, moves or divides it. Only a face that a step creates gets a new one.
- **All pieces of a divided face have the same name.** Their neighbours tell them apart.
- **Merged faces keep all their names**, and any of them finds the face. Where one name is needed, it is the first in order.
- **A list inside a name longer than 256 characters** becomes a checksum, `~` and hexadecimal digits. Otherwise names would grow with every step.
- **The line on which a round face closes** has no name.
- **A name with `#` is weak.** It depends on places, rounded to 0.0001 mm, and is never enough to find a part.

## Why a name is stable

It consists only of IDs, which a document never gives out twice, and of roles. The order of Open CASCADE's lists, memory addresses, threads, display names and the place of a step in the
history are not in it. Every list is sorted by its text, byte by byte. So the same document gives the same names on every system. The tests build the same models with the kernel's
parts numbered backwards and shuffled, with steps in another order, after undo and after opening, and compare all names. The names of one model are kept in `bin-names.txt`,
which each system that runs the tests has to reproduce.

| Promised | Not promised |
|---|---|
| Changing a size, renaming, or adding a step keeps the names of all faces that are still there | A line that is deleted and drawn again has another ID. Its face has another name and can only be guessed |
| The same document has the same names on each system, also after opening | A weak name: another shape can give it to another part |
| A reference is never moved to another face without saying so | That it is found. Two equal candidates are lost, although a person could tell which was meant |
| A file with names of an older rule opens with its references whole | Faces of a new version of an imported file: they are numbered in the order of the file, and nothing connects two files |

A part made from a reference is called after the name **that is stored**, not after the one that the reference finds today. And the ends of an extrude keep the region as it was chosen. So when a line of the
outline is drawn anew and accepted, only the face of that line is new, and what hangs on the ends and on the fillet stays found.

## How a name comes about

```mermaid
flowchart LR
  op["Operation of Open CASCADE"] -->|"its history"| trace["kernel::Trace"]
  trace --> made["kernel::Made<br/><small>shape, and for each face what it comes from</small>"]
  before["FaceNames of the body before"] --> follow["naming::follow()"]
  made --> follow
  follow --> solid["eval::Solid<br/><small>shape with its FaceNames</small>"]
  solid --> index["naming::Index<br/><small>names of edges and corners, worked out when asked for</small>"]
```

Only names of faces are kept. Those of edges and corners follow from the faces that meet there. `Solid` holds the map, so it is made on the thread that rebuilds, never changes, and is counted in and
dropped from the [cache](rebuilding.md#steps-keys-and-the-cache) together with its shape.

A face that a step leaves without a name is a fault of HackCAD: `eval::run()` gives it a weak name such as `extrude-1/unnamed#1` and the log says so. Nothing fails.

## Finding a part again

```mermaid
flowchart TD
  start(["name and fingerprint"]) --> name{"parts with this name?"}
  name -->|"one"| alone{"one piece of several before,<br/>and now other neighbours?"}
  alone -->|no| found(["found"])
  alone -->|yes| score
  name -->|"several"| pieces{"does the step take several,<br/>or a plane and all lie in one?"}
  pieces -->|yes| found
  pieces -->|no| near{"exactly one with<br/>the same neighbours?"}
  near -->|yes| found
  near -->|no| score
  name -->|"none, or a weak name"| score["compare with the fingerprint"]
  score -->|"80 % alike, and 10 points ahead of the second"| likely(["likely"])
  score -->|"less, or two about equal"| lost(["lost"])
```

| Counts in the likeness | Share |
|---|---|
| The same neighbours | 40 % |
| Direction | 25 % |
| Position. Nothing beyond a quarter of the diagonal of the body | 25 % |
| Size | 10 % |

Only parts of the same form are compared, so a flat face is never a guess for a round one. Parts at least 40 % alike are kept as candidates, at most three.

**A guess changes nothing that is stored.** What *likely* means depends on who asks:

| Who asks | Found | Likely | Lost |
|---|---|---|---|
| A step of a body (`Step::picks`) | Computed | Computed with the guess, and marked "to check" | Fails, with the name of what is missing. Never computed with the rest |
| A [sketch on a face](sketches.md#when-the-face-moves-or-disappears) | Follows | Stays where it was and is marked | Stays where it was and is marked |
| A [projected edge](projected-edges.md#following-the-source) | Follows | Stays where it was and is marked | Stays where it was and is marked |
| A [dimension on a drawing sheet](drawings.md#dimensions) | Follows | Keeps its last value, is marked and left out of exports | Keeps its last value, is marked and left out of exports |
| A [mark on a face](machined-faces.md#what-is-kept), machined or datum | Follows, on every piece of a divided face | Listed as to check, shown nowhere | Listed as gone, shown nowhere; a tolerance that needs it is left out of exports |

Accepting a guess is a command like any other, so undo takes it back. The fingerprint is renewed whenever the part is found, and left alone while it is likely or lost: the old place is what a person
wants to see then.

## In the file

```json
"face": {
  "feature": "extrude-1",
  "path": "extrude-1/region(line-1,line-2,line-3,line-4)/end",
  "seen": { "form": "flat", "centre": [40, 25, 12], "direction": [0, 0, 1], "size": 4000, "diagonal": 95.1, "neighbours": ["extrude-1/line-1/side", "..."] }
}
```

`source` of a projected edge has the same members. `pieces` and `twins` are added when the reference stood for several parts, or others had its name. A reference without `seen`, from an older file, is
found by its name or lost; a [sketch](sketches.md) or edge that finds its part gets a `seen` with the next command.

`naming` in the manifest and in each line of the journal is the **version of the rules**. Version 0 called the ends of an extrude `extrude-1/profile/end`; version 1 calls them after their region. Opening a file
turns the names into the current ones, also those of neighbours. To change a rule:

1. Add a step to `current_scheme()` in `scheme.cpp`. It gets the name of one face and returns the new one.
2. Raise the [format version](files.md#to-change-the-format) too, as an older HackCAD would not find the new names.
3. Raise the version of each type of step whose names change, or the cache gives the old ones.
4. Add a file with the old names to `tests/core/samples/`, and renew `bin-names.txt`.

A file of a newer HackCAD that is opened all the same keeps its number. Names that this version cannot read are lost and marked.

## What a new type of step supplies

| The step | supplies |
|---|---|
| All | A name for every face, by giving `follow()` the history of its operation and a function that names what it makes. Roles are short, fixed words. `names_test` runs a list of steps and refuses an unnamed face; add yours |
| Makes faces from an outline (extrude, revolve, sweep, loft) | The IDs of the pieces and the region as it was chosen. Start and end as roles |
| Works on chosen edges or faces (fillet, chamfer, shell, draft, hole) | `Step::picks`, with `Takes::several` where all pieces are meant. `Inputs::picks` has them found. Names through `made_from()`, with the stored name |
| Copies (pattern, mirror) | `copied()` with a place in the pattern that does not change when the pattern grows |
| Placed parts | the way through the sub-assemblies, `inst-4/inst-2`, before the name of the face in the part ([Assembly](assembly.md)) |
| Divides a body | Which piece is which body, by a name and not by an order |
| Imports | `import-1/face-7`: the step and the number of the face in the kept shape, which is the same each time. There is no history; a changed file is a new step |
| Is cut by itself or joined | Nothing: `combine_traced()` gives the history |

If Open CASCADE reports too little, add it in `trace.cpp`, which is the only place that reads its history. Never fill a gap by looking for a similar place: a gap has to be seen as one.

## Repairing

The view `rebuild` lists the steps and sketches that need someone, the view `repair` what a sketch is missing, in words, with the candidates. `RepairMode` shows it as the card DLG-MODEL-01. It opens from Fix… in the strip
above the 3D view, from "1 step to check" in the status bar, and from the command search.

**Where the card goes** (`RepairCard::sizeIn()`). The card sits in the view beside the widget in the view's corner, or below it, with the least width that holds it; long texts make it wider before it scrolls. Where it has to scroll it is tried first in its usual arrangement and then in the narrow one (`arrange(lines, isNarrow)`): the buttons below each other, and each text of the box about the missing part (E7) with its pager ("‹ 1 of 2 ›") below it, at the start of the line, with its own width. With letters 3.4 times as wide the narrow card needs about 470 px, where the usual one needed 617 px with its scroll bar and so fell back to the whole width, over the corner widget. `viewport_repair_test` `itKeepsClear` checks that the card stays clear of the corner widget in a 1024 x 640 window at 200 % with letters up to 6.4 times as wide (DLG-MODEL-01).

| In the 3D view | Meaning |
|---|---|
| Small cross | Where the part was |
| Thick amber outline | The candidate that the card names |
| Thin amber outline | The other candidates |
| Dashed line | From the old place to the candidate |

Enter takes what has the focus, the arrow keys go through buttons and candidates, Esc closes the card and leaves the mark. With nothing similar the next click in the model chooses. "Keep its shape" turns a projected edge into an ordinary one.

## The corpus

`tests/naming/` keeps models as they are after each of their steps, edits them, and looks whether each chosen part is where it must be. That place is written down as geometry, so a wrong name cannot
confirm itself. It runs with the core tests in about 3 seconds.

| Now | |
|---|---|
| Models | 51, one after each step of 7 designs: a plate, a row of blocks, and the phone stand, the shelf, the ESP32 case, the drilled bracket and the Gridfinity bin of the tutorials |
| Edits | 249, of which 247 can be rebuilt. The other two take away the body that a hole needs |
| References | 1051 right, 1 marked as likely, 2 lost, **0 wrong** |

A wrong one fails the test, as does less than 95 % of rebuilt edits or any difference from `accepted.txt`. A document can hold only blocks yet, so the models are made of steps of the tests (`steps.cpp`) with the
kernel's holes, cuts, fillets, chamfers and patterns.

**To add to it,** with a new type of step or after a report of a lost reference:

1. Add the model to `models.cpp`: its sizes, its steps, and for each chosen part where it is (`At`).
2. Add an edit of each of the six kinds: another size, divide, merge, draw again, another order, suppress.
3. Run `naming_tests`. It prints the new numbers. Look at each line that changed, then put them into `accepted.txt`.
4. `gaps.txt` lists the kinds that a type of step lacks, at present nine. Take out those you have added.

When a command replaces a step of the tests, the model should use the command.

## What it costs

On the model with 50 steps of the [rebuild benchmark](rebuilding.md#tests-and-times) about 2 % more time, and no step more: 773 ms instead of 757 for all, 39 instead of 37 for the last.

## Files

| File | What it does |
|---|---|
| `src/core/kernel/history.h` | `Made`, `From` and the operations that give a history. No Open CASCADE in it |
| `src/core/kernel/trace.h` | Reads the history of Open CASCADE |
| `src/core/kernel/anatomy.h` | Which faces meet in which edge and corner; form, centre, direction and size of a part |
| `src/core/naming/names.h` | Makes names, and `Index`, all names of one body |
| `src/core/naming/reference.h` | `resolve()`, the fingerprint, and all its limits as constants |
| `src/core/naming/stored.h`, `scheme.h`, `words.h` | Fingerprints in files; versions of the rules; names in words |
| `src/core/attach/body.h`, `repair.h` | Bodies as sketches see them; `clicked_face()`, a face of a body by its number with its name, for the views `sketch_face` and `face_name`; the view `repair` |
| `src/shell/repair_mode.h`, `repair_card.h`, `repair_state.h` | The repair in the window |

| Test | What it checks |
|---|---|
| `tests/naming/names_test.cpp` | R-HIST-004: each kind of name, other orders, every step of the tests names every face |
| `tests/naming/resolver_test.cpp` | R-HIST-005: found, likely, lost, divided, two alike; lost with no candidates when no fingerprint is stored (C14) |
| `tests/naming/corpus_test.cpp` | R-HIST-007, and that a resolver that is made to answer wrongly is caught |
| `tests/core/repair_test.cpp`, `files_test.cpp` | R-HIST-005 C15 and R-HIST-006: guesses, a sketch and a projected edge that stay through rebuilds, opening (kept where it was, to check, no change of the file, C11), saving, undo; files of the older form |
| `tests/shell/viewport_repair_test.cpp` | The card, the marks, the keyboard, three themes; also at 200 % |

## Known limits

- **Only sketches and projected edges have references in a document.** Steps with `picks` exist in the tests only. So there is no command to remove or replace a reference of a step, and nothing checks yet that a chosen part exists before that step (R-HIST-006.C4, C5).
- **Deleting a step does not name those that use it** (R-HIST-006.C7), because no command of the window deletes one.
- **While picking, the whole model is shown,** not the model as it was before the step (R-HIST-006.C9).
- **"Top face" and "Bottom face"** assume that an extrude goes up. When extrudes get directions, `words.cpp` has to know them.
- **After opening**, the references of sketches are checked on the thread that opens the project, which builds the bodies with sketches on them there.
- **The corpus has 51 models.** Version 1.0 needs 200 and no gaps (R-HIST-007.C8).

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-30 | Edit and Suppress of a failed step work (audit, #402) |
