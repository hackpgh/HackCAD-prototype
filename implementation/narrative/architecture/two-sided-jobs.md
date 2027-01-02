---
title: Jobs that cut both sides
---

# Jobs that cut both sides

How HackCAD turns a blank over, holds it on two pins, says in words how to turn it and writes each side as a drawing, as the code is built (#94).
It implements R-CAM-017 to R-CAM-019 on the screens DLG-CAM-02, SCR-CAM-04 and SCR-CAM-01, and builds on [machining jobs](machining-jobs.md) and their
[toolpaths](toolpaths.md).

!!! warning "Nobody has turned a blank with it"
    Turns, pins, paths and drawings are checked against each other by calculation. No machine has cut a job from both sides yet. Try the first one in scrap.

## What a member can do

- **Add setup** opens a panel. It asks how the blank is turned: **On X axis**, **On Y axis** or **Same side up**. The view shows the blank turning, with its front edge marked,
  and **Replay** shows it again. When the system asks for less motion, three still pictures stand in the panel instead.
- Two **registration pins** go into the margin, on the line around which the blank turns. The panel shows how wide they are and how far from the edge; both can be typed.
- The first setup drills the pin holes first, through the blank and 6 mm into the board under it.
- The outline moves to the last setup and is cut last there.
- A pin that does not come back to its hole is named with the distance, and the job is not ready.
- **Setup sheet** shows one page for each setup: the bits, the steps, how to turn the blank, where the zero is and whether the pin holes line up.
- **Export side as DXF…** and **Export side as SVG…** in the menu of a setup write that side as a drawing for other CAM software.

## Which way it turns

| Choice | What the member reads | A point of the blank goes |
|---|---|---|
| On X axis | Turn the blank over so that the front edge goes to the back. | from `y` to depth of the blank − `y` |
| On Y axis | Turn the blank over so that the left edge goes to the right. | from `x` to width of the blank − `x` |
| Half round, between two setups that are turned differently | Turn the blank half round on the table so that the front edge goes to the back. The same side stays up. | both |

The turn is about the middle of the **blank**, not of the part, so a part off the middle of its blank lies elsewhere after it. The words, the pictures, the pin check and the place of every cut are
worked out from the same turn. A first setup that cuts the underside says that the blank is laid as drawn and then turned over.

!!! danger "Two pins also fit the wrong way"
    Pins that lie evenly about the middle fit too when the blank is turned over the other edge. Mark the front edge of the blank with a pencil and read the sentence before the turn.

## Where the pins are

- Between a pin hole and the edge of the blank, and between it and the part, stay at least 3 mm. The margin has to be the pin plus 6 mm wide, otherwise the panel says how wide and offers **Use this margin**.
- **The bit of the outline needs room too.** It passes between the pin and the part and keeps 1 mm away from the pin. With a 1/4 in pin and a 1/4 in bit the margin has to be 0.658 in. In a margin of 1/2 in the pins
  fit but the outline has no path. The panel and the operation say which margin is enough, or take a narrower bit.
- No other cut gets a path that comes within 1 mm of a standing pin.
- **A pin may stand in the part** when a member types such a place. The panel then says that its hole stays there. A place outside the blank or too near to an edge is refused.
- **Pins must not be long.** They stand 6 mm in the board and in the lower half of the blank. The panel and the sheet say the longest length.
- All pins of a job are equally wide, because one bit drills them.

## A side as a drawing

The drawing shows the side from above with the zero of its setup at the origin. It holds the finished outlines, not the way of the bit.

| Layer | What is on it |
|---|---|
| `POCKET-9.525MM` | What is cut that deep from the top of the blank as it lies then. The word is the kind of cut, the number is always in mm |
| `OUTLINE-THROUGH`, `DRILL-THROUGH` | What goes through the blank |
| `PINS` | The pin holes. They are in the drawing of every setup, so the two sides can be laid on each other |

Nothing is written when an outline is open by more than 0.001 mm; the message names the operation and the place. A cut that a drawing cannot show is named and left out.

## How the parts fit together

```mermaid
flowchart TD
  job["Job<br/><small>setups, flips, pins</small>"] --> turn["turn<br/><small>which way, words, pins, check</small>"]
  turn --> view["view setup_turn"] & paths["pin_work<br/><small>pin holes, keeping off pins</small>"] & side["side_export"]
  view --> panel["SetupPanel"] & layer["TurnLayer<br/><small>the blank turning</small>"] & sheet["SetupSheet"]
  side --> file["DXF or SVG<br/><small>writers of the laser files</small>"]
```

| File | What it does |
|---|---|
| `src/core/cam/turn.h` | The turn between two setups, its sentence, the places of the pins and their check |
| `src/core/cam/pin_work.cpp` | The path of the pin holes, and the check that no cut hits a pin |
| `src/core/cam/turn_view.h` | The view `setup_turn`: words, places and pictures of the turn, also for a setup that is not made yet |
| `src/core/cam/side_export.h` | The drawing of one side, written with the [writers of the cutting files](cutting.md) |
| `src/shell/setup_panel.h`, `setup_work.h` | The panel, and what it asks and does |
| `src/shell/turn_layer.h`, `turn_picture.h` | The blank turning in the view, and the still pictures |
| `src/shell/setup_sheet.h`, `setup_sheet_dialog.h` | The pages of the sheet and their preview |

## Known limits

- **Never tried on a machine**, and no blank was turned by hand with it.
- **The setup sheet is printed** only for a job that [can be posted](g-code.md). Until then it is marked NOT READY TO RUN.
- **The part does not turn in the animation.** Only the blank does; the part stays where it is, faint.
- **Pins cannot be dragged** in the view. Their distance from the edge is typed.
- **The setup sheet does not draw the clamps.** It asks to keep them away from the holes of the pins and from what is cut. The [simulation](toolpath-simulation.md#jobs-with-two-sides) checks the clamps that were entered.
- **[Reliefs](reliefs.md)** have no cuts yet (#99), so they are not in a path. The job names them as uncut.
- **Round bits leave round corners.** The drawing has the corner as it is in the model.

## Where the numbers come from

The 1/4 in pin, 3 mm of material, 6 mm in the board and 0.05 mm of difference come from the requirement, which marks the last three as assumed.
The 1 mm between a bit and a pin and the longest length of a pin are our own choice. No published figure was looked up.

## Tests

| Test | What it checks |
|---|---|
| `turn_test.cpp` | Sentence, pictures, places and cuts of every turn against a calculation of its own |
| `pin_test.cpp` | The router table, a pin off the axis, a narrow margin, typed places, the bit of the outline. On 24 sets of random blanks, parts, zeros, turns and pins, a model of the blank is cut and turned: the holes come to the pins and no cut does |
| `simulated_pins_test.cpp` | Both sides in the [simulation](toolpath-simulation.md#jobs-with-two-sides), with pins as obstacles |
| `side_export_test.cpp` | Both sides read back: layers, mirroring, zero and closed outlines, the same places as the paths; an outline with a gap |
| `viewport_setup_test.cpp` | The panel, the time of the animation, its last picture against the second setup, less motion, the sheet, a file of a side |

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-31 | The page: turned setups, pins, the setup sheet as a preview and the drawing of a side (#94) |
| 2 | 2026-12-31 | The simulation of both sides, clamps and pins (#94) |
| 3 | 2026-12-31 | The setup sheet is printed (#96) |
| 4 | 2027-01-01 | Reliefs are bodies now, without cuts (#98) |
