---
title: Electronics modules and the mounting plate
---

# Electronics modules and the mounting plate

Finished boards that people buy, such as an ESP32 board or a relay, and what holds them in a print, as the code on `main` is built (#121, #124). It
implements R-ELEC-023 (modules, standoffs, room and port check), R-ELEC-024 (mounting plate), R-ELEC-025 (a board typed from measurements),
R-ELEC-039 (a board from a photo) and R-LIB-017 (the modules of the library) on the dialogs DLG-ELEC-01, DLG-ELEC-06, DLG-ELEC-07 and the panel SCR-ELEC-09. How parts of the library are
kept and inserted is on [Library parts](library.md) and [Inserting library parts](inserting-parts.md); drawing a board of your own is on
[Circuit boards](circuit-boards.md).

## What a member can do

- **The Electronics shelf** has finished modules at their real size. The details of a module name the version that was measured, its holes and its ports.
  Measure your own before you print: boards with the same name from other makers differ.
- **Insert as Part + standoffs** puts printed standoffs under the module, 5 mm high unless another height is typed. With a hole in the board, the
  standoff has a hole for a heat-set insert. Without, four supports hold the corners.
- **Mounting plate**, in the Electronics tools, carries the ticked modules on one plate. Modules that are too close move apart to 2 mm, or the
  spacing that is typed. The plate fits itself to them, with 3 mm around, or takes a typed size. The number of standoffs and the inserts to use are shown.
- **Reference board** is for a board that is not on the shelf: type its size, holes and ports as measured. It is then a module like the others.
  **Board**, then **Type measurements**, leads there too.
- **Board from a photo…** in that panel is for when no callipers are at hand: trace the board over a phone photo with a ruler in it. See
  [Board from a photo](#board-from-a-photo).
- **Design check** looks at the modules inside a case. It says how much room is around each and whether each port has an opening in front of it. A click
  on a line shows the place. After a change it says "Out of date"; **Run again** checks once more. While a circuit board is open, the same tool checks
  that board.

## The modules and where their sizes come from

All were checked on 2026-12-30. "Own" is a value HackCAD chose because the source does not state it.

| Module | Source | Not stated there |
|---|---|---|
| ESP32 DevKitC V4 | Espressif's dimension drawing of the board (27.94 × 48.26 mm, no holes) and the ESP32-WROOM-32 data sheet | Thickness and USB opening: own |
| ESP32-C3 SuperMini | The page of the maker, nologo.tech (18.00 × 22.52 mm), and GCT's drawing of a USB-C socket for the opening | The place of the first pins and how far the USB socket stands out were read off a picture; thickness and height: own |
| TMC2209 driver | Watterott's board file of the SilentStepStick v2.0 (15.24 × 20.32 mm) | Height: that of Pololu's carriers of the same size |
| DRV8833 driver | Pololu 2130, drawing md17a | |
| A4988 driver | Pololu 1182, drawing md09b | |
| Relay, 1 channel, 5 V | Pololu 2480, drawing rly01a (25.4 × 29.2 mm, four holes) | |
| Buck converter, 5 V, 2.5 A | Pololu 2858 (D24V22F5), drawing reg19a (17.8 × 17.8 mm, two holes) | |
| L298N driver | Handson Technology's data sheet MDU-1049 (43 × 43 mm in its drawing; its text says 34 × 43 mm) | The four holes are not dimensioned: read off the picture, about 3 mm at about 37 mm |
| FluidNC, 4 axes | Board file V2.6 of TMC2209_4x_DK (100 × 75 mm) | Heights and the USB end: own; which power terminal is plus is not stated |
| DM542T driver | StepperOnline's manual, figure 1 (118 × 75.5 × 25.5 mm) | Thickness of the foot and the places of the terminals: own |
| LED stick, 8 × WS2812B | Adafruit 1426, drawing and board file | |

**LM2596 buck converters are left out.** They are sold by many makers with different holes, and no reliable drawing was found. Measure yours and type it as a
Reference board. The same goes for relay boards other than the one above.

## In the data

A module is a library part whose `electronic` has a `board`: `thickness`, `underside` (the height of its lower face in the frame of the part), `version`,
`corners` for supports where it has no holes, and `keepOut` areas, such as in front of an antenna. A port has `up`, the height of the middle of its
opening. `foot` in the part says which height stands on the face when it is inserted, so that the standoffs lift the board.

`Module` (`src/core/electronics/modules.h`) is the common form: a library module and a typed board look the same to the plate, to the check and, later,
to [an enclosure](enclosures.md).

| Step | Settings |
|---|---|
| `mounting_plate` | `modules` (IDs of steps), `thickness` 3, `standoff` 5, `spacing` 2, `fixing` (`insert` or `screw`), `z`, and `length` and `width` when typed |
| `reference_board` | `length`, `width`, `thickness` 1.6, `above`, `below`, `hole` with `across` and `along`, or `holes` with a place each, `ports`, and `photo` when it is kept: `image` in Base64 and its `trace` |

Commands: `add_mounting_plate`, `edit_mounting_plate`, `add_reference_board`, `edit_reference_board`. Views: `modules`, `mounting_plate_preview`,
`reference_board_preview`, `reference_board_photo` (a kept photo with its trace) and `design_check`, which is read apart from the window and can be stopped.

## How it works

- **Standoffs** (`standoffs.h`): `fixing_for()` takes the largest metric screw that passes the hole and has a heat-set insert. A corner support reaches 2 mm
  under the board and rises beside it with 0.2 mm of room.
- **Pushing apart**: two modules that are too near move along the direction in which they overlap least, each by half. The places are changed with the
  same command, so one Undo takes all of it back. Where the standoffs stand is worked out each time the plate is built, so they follow a module that is
  moved later.
- **The plate is one body.** It counts in the cut list, on the Print tab and in Print BOM by its placings, as every part does.
- **The check** measures with `gap_beside()` of the [kernel adapter](kernel.md). What holds the module is left out. Less than 1 mm of room is a warning, and so
  is an opening whose middle is more than 1 mm from that of the port. An opening counts when it is within 30 mm in front of the port.

## Board from a photo

Put the board on a table with a ruler beside it and take the photo from straight above. Then:

1. Open the photo, draw a line along the ruler and type how long that piece is.
2. Trace the board: four corners, a circle on each hole, a box on each port. HackCAD does not find them by itself.
3. Type the true length of the board's long edge. Everything is scaled to it.
4. **Use these measurements** fills the Reference board panel, where every number can still be changed.

**The arithmetic** is in the core (`src/core/electronics/traced_board.cpp`), reached through `hc_traced_board`. The dialog sends places in pixels of the photo
and gets back what is missing, the length by the ruler, and the finished settings. An edge within 2° of level or upright is made straight. When the ruler and the
typed length differ by more than 3 %, a warning says that the photo was probably tilted; the typed length is used.

**Files from strangers** (`src/shell/photo_file.cpp`):

| Check | Limit |
|---|---|
| Kind, by the first bytes and not by the name | PNG; JPEG and HEIC where they can be read |
| Size of the file, before it is read | 100 MB |
| Size of the picture, from its head, before anything is decoded | 64 megapixels, and at least 50 pixels each way |
| Size it is decoded at | 2400 pixels on the longer side |
| Time | 30 seconds |
| A file that ends too early | Refused: Qt itself would show the rest in grey and call it good |

The checks of the first bytes, the time and the end of the file are in `picture_bytes.h`, which the [pictures of reliefs](reliefs.md#pictures-from-strangers) use too.

All of it runs apart from the window (`LatestJob`), and closing the dialog ends it. The limits are our own values.

**Which photos open.** PNG opens everywhere. JPEG opens with the plugin of Qt where there is one, otherwise with Image I/O of macOS (`photo_system_mac.mm`), which
reads HEIC too. **The packages for Windows and Linux have no reader for JPEG:** the one of Qt needs libjpeg-turbo, which is not among our
[libraries](https://github.com/hackpgh/HackCAD-prototype/blob/main/docs/dependencies.md). There the app asks for a PNG.

**Privacy.** A phone writes the place, the time and the camera into every photo. The photo is kept only when **Keep the photo in the project** is ticked. What is kept is a new
picture, drawn upright from the decoded points and at most 2400 pixels long. It has none of those data, nor the name or the path of the file. What can be seen on the photo stays on it, and
a project that is published or sent takes the photo along.

| File | Role |
|---|---|
| `src/shell/photo_file.h`, `.cpp` | `photo_file::read()`, `decoded()`, `endings()`: the checks, the decoding and the picture to keep |
| `src/shell/photo_system.h`, `photo_system_mac.mm`, `photo_system_none.cpp` | What the operating system reads |
| `src/shell/photo_canvas.h`, `.cpp`, `photo_canvas_input.cpp` | `PhotoCanvas`: the photo, the ruler line and the trace, by mouse and by keys |
| `src/shell/board_photo_dialog.h`, `.cpp` | `BoardPhotoDialog`: DLG-ELEC-07 E5 to E8 |
| `src/core/electronics/traced_board.h`, `.cpp` | `traced_board()`: from pixels to a Reference board |

## Known limits

- The plate works where the modules stand in the design, not where an assembly places them, and refuses a module that hangs on a joint, stands on edge or
  is upside down.
- Modules moved after the plate was made are pushed apart again only when the plate is edited. A plate whose module was deleted says so until it is edited.
- Standoffs lower than the pins or parts under a board are refused.
- A typed board is drawn as the bare board; the tallest part is a number. A port without a height is compared sideways only.
- The check says "not checked" for a module that is inside no body. E-stops, batteries and cables are on [Safety checks and cables](safety-checks.md).
- A board traced on a photo has four corners; trace another shape as the rectangle around it. A tilted photo is noticed and not straightened. Heights of ports cannot be
  seen from above and are typed.
- JPEG photos do not open in the packages for Windows and Linux, and HEIC photos open on macOS only.
- No board was traced from a real photo. The tests trace pictures that they draw themselves.
- The sizes were taken from drawings. No module was measured and no plate was printed.

## Tests

| Test | Covers |
|---|---|
| `tests/core/library/electronic_test.cpp`, `standoffs_test.cpp` | `modules.*`: R-LIB-017 and the standoffs of R-ELEC-023 |
| `tests/core/library/mounting_plate_test.cpp` | `mounting_plate.*`: R-ELEC-024 |
| `tests/core/library/typed_board_test.cpp` | `reference_board.*`: R-ELEC-025 |
| `tests/core/library/design_check_test.cpp` | `design_check.*`: R-ELEC-023 C6 |
| `tests/shell/viewport_modules_test.cpp` | The three panels with the mouse and keyboard, an inch project, the details of a module |
| `tests/core/library/traced_board_test.cpp` | `traced_board.*`: the arithmetic of R-ELEC-039 C2 to C5 |
| `tests/core/library/board_photo_test.cpp` | `board_photo.*`: a kept photo in the project, its removal, what is refused |
| `tests/shell/photo_file_test.cpp` | Broken, cut off, wrongly named and far too large files; a photo lying on its side; nothing of the camera in what is kept |
| `tests/shell/photo_plain_test.cpp` | The same without the picture plugins of Qt, as in the packages |
| `tests/shell/board_photo_test.cpp` | The way from a drawn photo to the board with the mouse and keys, a ruler that disagrees, the saved project searched for the camera, the place and the path |
| `tests/shell/screens/elec_modules.cpp` | The clauses of DLG-ELEC-06, DLG-ELEC-07 and SCR-ELEC-09 |

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-30 | The page: modules, standoffs, the mounting plate, boards from measurements and the check (#121) |
| 2 | 2026-12-31 | The check of E-stops, batteries and cables is on its own page (#123) |
| 3 | 2027-01-01 | Enclosures are on their own page (#122) |
| 4 | 2027-01-01 | Board from a photo (#124) |
| 5 | 2027-01-01 | The checks of picture files are shared with reliefs (#98) |
