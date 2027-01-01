---
title: Boards linked from KiCad
---

# Boards linked from KiCad

How a board that is designed in KiCad gets into a project, follows its file and can be copied, as the code on `main` is built (#117).
It implements R-ELEC-020 (link), R-ELEC-021 (reload) and R-ELEC-022 (copy) on the dialog DLG-ELEC-01 and the page SCR-ELEC-04, for A-ELEC-1,
A-XCH-1 and A-FILE-1. A linked board is a [circuit board](circuit-boards.md) like any other, with a link to its file.

!!! note "Tried with KiCad's demo boards, not with the program"
    The reader was compared with [39 boards that KiCad saved](#tried-with-real-boards). KiCad itself was not installed, so a reload while somebody works in KiCad has not been tried.

## What a member can do

- **Board**, **Link a KiCad file** takes a `.kicad_pcb` file of KiCad 9 or 10, or a STEP export. The same card opens from the suggestion
  that a board with more than 50 connections shows.
- The board stands in the model with its holes and parts, has a violet chip "Linked · KiCad" with a lock, and can be used for a case, a joint or a sketch.
- It cannot be changed here. Trying to says "This board comes from KiCad. Change it there, or click Make a copy."
- When the file is saved in KiCad, the board follows, and a banner says what changed. **Show changes** lists it.
- When the file is gone, half written or damaged, the last good board stays. The banner says so and offers **Locate file** for a missing one.
- **Not taken from the file** names everything that is in the file but not in HackCAD, with its place.
- **Make a copy** makes a board that can be edited and no longer follows KiCad.

## How the parts fit together

```mermaid
flowchart TD
  file[".kicad_pcb or STEP"] --> own["a process of its own<br/><small>hc_read_board: kicad_read.h, step_board.h</small>"]
  models["3D models<br/><small>linked_models.h</small>"] --> own
  own -->|"one package"| cmd["link_board, reload_board<br/><small>linked_commands.cpp, linked_reload.cpp</small>"]
  cmd --> layout["layout of the type milled with a link<br/><small>linked.h</small>"]
  layout --> form["common form<br/><small>board_form.h</small>"] --> solid["the 3D bodies"]
  layout --> views["views board, linked_boards"] --> shell["LinkedPanel, LinkedBanner, LinkChip"]
  watch["LinkedBoards<br/><small>watches the file</small>"] --> own
```

| File | What it does |
|---|---|
| `src/core/electronics/sexpr.h` | Reads the text of the file into a tree, within limits, and gives the line of the first fault |
| `src/core/electronics/kicad_read.h`, `kicad_outline.h`, `loops.h` | Outline, holes, parts, pads, traces and vias of a `.kicad_pcb` file |
| `src/core/electronics/step_board.h` | The board, its holes and its parts in a STEP export |
| `src/core/electronics/linked.h`, `linked_words.cpp` | What the document keeps of a link, and the words for what was not taken |
| `src/core/electronics/linked_models.h`, `linked_paths.h`, `linked_files.h` | 3D models, the stored path, and reading files |
| `src/core/electronics/linked_commands.cpp`, `linked_reload.cpp`, `linked_gone.h`, `linked_copy.cpp` | Link, reload with its list of changes, items that are gone, and the copy |
| `src/core/electronics/linked_placed.cpp`, `board_features.h` | The linked parts as footprints, and the steps that make the bodies |
| `src/shell/linked_boards.h` | Watches the files and starts a reload |
| `src/shell/linked_panel.h`, `linked_banner.h`, `link_chip.h`, `board_mode_linked.cpp` | The panel, the banner, the chip and the locked tools |

| Command or view | What it does |
|---|---|
| `link_board` | Adds the board from a file that was read |
| `reload_board` | Loads it again; refused as unchanged when the content is the same |
| `copy_linked_board` | An editable copy; refused with `too_many_layers` above two copper layers and with `tracks_many` when traces were left out |
| view `linked_boards` | Every link with its path, hash and last changes |
| view `board`, member `link` | The same for one board, with what was not taken |

Every command that would edit a linked board is refused with `linked_read_only`.

## Places and turns

KiCad measures y downwards, HackCAD upwards, so `y = −y` of the file. The origin is the middle of the board when it is linked and stays there at a
reload; otherwise a longer board would move every part. A part on the back is seen from the top like all others. The tests compare the
places with values that were worked out by hand, for parts on both sides and at 0°, 90° and odd angles.

Joints, sketches and cuts hold on to the identifiers that KiCad gives to each item, so a new reference or place does not matter. STEP files have
none; there an item is matched with the one of the same kind within 0.5 mm, then with the nearest of equal size. Up to 2,000 removed items are
remembered, so a feature that needed one fails with its name, not with a number.

## When a reload starts

- When the project is opened and the content of the file differs, and when the system says that the file changed and it has been still for 0.5 s. In the tests the new
  board was there 1.1 s after the file was written; the requirement allows 2 s to the start.
- Nothing asks the file regularly. A network drive that reports no changes is noticed when the project is opened again.
- While another tool or a sketch is open, the new board waits. A changed 3D model file alone starts nothing.
- A reload is one undo step. Undo does not load the file again, and steps that could be redone are gone.

The path is kept relative to the project, with `/`, when both share a folder, so the project can be moved with its board. A path outside the
project's folder can still hold a name, such as the name of a person. Texts show only the file name; pointing at it shows the path. A path from
another computer is not touched until **Reload** is clicked.

## Limits

| What | Limit |
|---|---|
| File | 100 MB, 20 million entries, 64 levels deep, numbers up to ±10,000 mm |
| Parts, mounting holes | 2,000 each |
| Traces and pieces of outline | 20,000; above it no traces are taken over |
| Pad holes cut in 3D | 400; above it none is cut |
| 3D models | 200 different, 50 MB each, 300 MB together |
| Things named as not taken | 200, then their number; missing 3D models come last, so they hide nothing else |

- **KiCad 8 and older, and newer than 10, are refused** with the version found. Export a STEP file instead.
- **A board whose outline has a gap is refused**, with the place of the gap. Other loose lines on the outline layer are left out and named.
- **3D models** are looked for in the folder of the board and in the folders of an installed KiCad, only as STEP.
  The variables `KICAD…_3DMODEL_DIR`, `KISYS3DMOD` and `KIPRJMOD` are known; a model behind another variable counts as outside. Embedded ones are not read.
  Otherwise the part is a block over its courtyard, with the height from the library or 2 mm, and is marked as estimated.
- **Not taken over, but named**: copper areas, inner traces, drawings on copper, texts, paste openings and unknown layers. A pad of an odd shape becomes a simpler one.
- **Only the nearest edge counts** for a connector. Openings for ports in a case are not built (R-ELEC-027).
- **It is not milled from here**, because HackCAD does not know its copper. Mill this board and the G-code of any job of its body are refused, and the reason names [Import copper layers](board-milling.md#a-board-from-files).
- **Its parts are not in the circuit** of the project, so they cannot be wired. A copy brings them in, as blocks without their 3D models.
- **The design check** only says that KiCad checks this board. A linked board is not offered on a mounting plate.

## Where the format comes from

The pages of KiCad's developer documentation, read on 2026-12-31: [S-expressions](https://dev-docs.kicad.org/en/file-formats/sexpr-intro/),
[board file](https://dev-docs.kicad.org/en/file-formats/sexpr-pcb/) and [footprint](https://dev-docs.kicad.org/en/file-formats/sexpr-footprint/), each last changed
on 2025-02-22. They do not list the version numbers; 20241229 for KiCad 9 and 20260206 for KiCad 10 are in the list of versions in the
[source](https://gitlab.com/kicad/code/kicad) at the branches 9.0 and 10.0. No code and no footprint was copied. KiCad 10 was the current version
([news](https://www.kicad.org/blog/), same day), and 11 a release candidate.

These points are not in the documentation. They were settled on 2027-01-01 with the demo boards in KiCad's
[source](https://gitlab.com/kicad/code/kicad), folder `demos`, branches 9.0 and 10.0:

- **The angle of a pad is counted from the board**, its place from the part. On StickHub, 170 traces end in the middle of pads of 39 parts at odd
  angles only when the place turns counter-clockwise. On vme-wren no pads of two nets touch; counted from the part, 729 pairs would.
- **A 3D model turns clockwise about x, then y, then z, and is shifted after that.** In CM5_MINIMA_3 only this puts all 67 feet of a connector
  (turned 90°, −180°, −90°) on its 67 pads; each other order or direction puts none there.
- **An embedded model** has a path that starts with `kicad-embed://`.
- **The folders below an installed KiCad** are `Contents/SharedSupport/3dmodels` in the app on macOS and `share/kicad/3dmodels` on Windows, as in
  [`common/paths.cpp`](https://gitlab.com/kicad/code/kicad/-/blob/10.0/common/paths.cpp), same day. Where an installer puts KiCad itself, and the
  folder on Linux, which each distribution sets, are assumed.

## Tried with real boards

The 39 demo boards were read by HackCAD and, separately, by a small script that knows nothing of HackCAD. They are not in the repository,
because their licence does not fit. 20 are of the 9.0 branch and 19 of the 10.0 branch. 31 carry the version number of KiCad 9, four that of KiCad 10,
and four one of a version between two releases.

- **38 are read.** Outline, mounting holes with a slot, parts on each side and all pads agree to within 0.003 mm, and the nets on the 13 boards where they were compared.
- **One is refused, rightly**: RoyalBlue54L-Feather of the 9.0 branch is damaged as published. The 10.0 branch has it repaired.
- **3D models**: seven STEP files of connectors and a coil come with CM5_MINIMA_3. All are read. The four that parts of this board use stand where their
  pads and courtyards are, one of them on the back; one is hidden in the file and was shown in a changed copy.
- **No demo board has a cut-out** inside its outline, so those were only tried with files of our own.

| Board | File | Parts, traces, vias | Time | Memory |
|---|---|---|---|---|
| Other boards | up to 6 MB | up to 300, 7,300, 800 | 0.02 to 0.07 s | |
| vme-wren, 12 layers | 68 MB | 1,507, 14,669, 4,374 | 0.4 s | 480 MB |
| jetson-agx-thor-baseboard, 10 layers | 83 MB, 11.6 million entries | 1,110, 11,415, 3,235 | 0.5 s | 610 MB |
| CM5_MINIMA_3 with its 3D models | 3 MB | 77, 1,896, 444 | 1.1 s | |

The times are for reading on a Mac with Apple silicon, without building the 3D board. The trial led to four corrections: a limit of 8 million entries refused the largest board, missing models hid the other things that were not
taken, `KISYS3DMOD` was not known, and STEP files with a degree without dimensions were refused ([Import](import.md#why-another-process-reads-the-file)).

## Tests

| Test | Covers |
|---|---|
| `tests/core/kicad/kicad_read_test.cpp` | The reader: both versions, places on both sides, damaged and cut-off files, limits, what is named |
| `tests/core/kicad/step_board_test.cpp` | STEP exports |
| `tests/core/kicad/linked_board_test.cpp`, `linked_file_test.cpp` | Link, reload, removed items, copy, saved projects and paths |
| `tests/shell/viewport_linked_board_test.cpp` | The dialog, panel, banner, watching the file and the copy, also at 200 % |
| `tests/shell/screens/elec_linked.cpp` | The clauses of SCR-ELEC-04 |

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-31 | The page: link, reload and copy of a KiCad board (#117) |
| 2 | 2027-01-01 | Tried with 39 boards that KiCad saved; turns of pads and 3D models confirmed, limit 20 million entries, missing models last (#117) |
