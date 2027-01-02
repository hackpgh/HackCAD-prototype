---
title: A case around a board
---

# A case around a board

How HackCAD makes a printed case from a board, as the code on `main` is built (#122, #124). It implements R-ELEC-026 (the case), R-ELEC-027
(openings for ports, finger notches, vents), R-ELEC-028 (openings for buttons and sticks), R-ELEC-029 (the outline of the case around the board, parts placed from the case), R-ELEC-030 (the Handheld sample) and R-ELEC-038 C2 and C7 (windows for displays), on the
dialogs DLG-ELEC-03 and DLG-ELEC-04 and the page SCR-ELEC-02. The boards themselves are on [Circuit boards](circuit-boards.md)
and [Electronics modules and the mounting plate](electronics-modules.md).

## What a member can do

- **Enclosure**, in the Electronics tools or in the right-click menu of a board, puts a case around a board drawn in the project, a module, a Reference
  board or a Mounting plate. Everything is filled in, so OK at once gives a case: a base and a lid, each a part that is printed.
- **The sizes come from the board.** The walls stand 1 mm from its edge (0 around a plate) and are 2 mm thick. Standoffs are under its holes, for heat-set
  inserts or for screws into the plastic. Above the tallest part there are 2 mm of room.
- **The lid** snaps on or is held by four screws. It can have a grille and the four holes for a fan of 30 or 40 mm.
- **Openings** are cut where a port meets a wall, 1 mm larger on every side. The list names the others and how far away they are. A card socket can have a
  finger notch. Slots go into the lid above parts that the library marks as warm.
- **Cutout** cuts openings into a shell that the member drew. Set to From board it makes one opening for every button and stick on the board, set to Ports one
  for every port. An opening for a control has the form of its cap and is 0.4 mm wider, with a chamfer of 0.6 mm outside. The four switches of a D-pad share
  one cross. A section through the chosen control shows switch, cap and shell to scale while the sizes are typed.
- **Windows for displays:** set to Displays, Cutout makes one window for every ticked display. It is as large as the picture and around the middle of the picture, which
  on most displays is not the middle of the glass. The clearance makes it larger; it starts at 0. A display the library does not have can be
  [measured](library.md#measure-my-display) from here.
- **The case follows the board.** A longer board or a port that has moved changes the case.
- **The outline of the case** is drawn around the board in Board view, dashed in violet and labelled REF. Before there is a case, a line 10 mm outside the board stands
  in for it. The list beside Fit turns it off or shows a sketch of the case instead. It is never copper, never exported and not seen by the design check.
- **Place from case** puts a part where an opening is: select the part, choose the tool, click the opening that lights up. Tab and Enter do the same. The part then
  follows the opening, and the chip beside it reads "Case → Part". A click on the chip turns it round, and the opening follows the part.
- **The Handheld sample** on the start screen is a finished project to start from: a board with ten buttons and a stick, mapped to pins and routed, a front and a back
  shell, caps, a 5 inch display and a battery pocket. It opens as a copy.

## What to check yourself

A wrong case is noticed after hours of printing. The dialog says this before OK:

- The case fits the sizes HackCAD has for the board. Measure the board you hold.
- The opening fits the port plus 1 mm, not the housing of the plug, which is often larger.
- A port that reaches into the wall has an opening there, but the board must go in at an angle. Whether it can is not checked.
- A part whose height nobody knows counts as 1 mm high, and is named.
- Corner supports carry a board without holes. Nothing holds it down.
- For buttons, HackCAD knows the switch and the shell. It does not know the cap: type its sizes as you measure them on the printed cap.
- A cap needs a flange that is wider than its opening, or it falls out. HackCAD does not check that, and it does not know how far a switch moves when it is
  pressed.
- A part placed from the case lies under the opening, seen from above. Whether its height is right is not checked.
- Displays with the same name differ between makers. Compare the size of the glass and the place of the picture with the one you hold.
- A window for a display has no ledge. HackCAD does not check whether the glass rests on the shell, nor cables and boards behind it. Print a thin frame first.
- Print one button opening and one cap first.

## In the data

| Step | Settings |
|---|---|
| `board_enclosure`, in the part of the base | `board` (the ID of its step), `wall` 2, `clearance` (1, or 0 for a plate), `standoff` 5, `fixing` (`insert` or `screw`), `size` of the screws, `lid` (`snap` or `screws`), `fan` (0, 30 or 40), `off` and `notches` (IDs of ports), `vents` |
| `board_enclosure_lid`, in the part of the lid | `of`, the ID of the step of the base |
| `board_cutouts`, in the part of the shell | `body` (the shell), `board`, `from` (`controls`, `ports` or `displays`), `off` and `notches` (IDs), `clearance` 0.4 (0 for displays), `chamfer` 0.6, `caps`: per control or D-pad its `shape` (`round`, `cross`, `stick`), `size`, `arm`, `height`, and for a stick `neck`, `thick`, `pivot`, `tilt` |

| `case_links` of a part on a board | per opening: `opening` (one edge of it), `drives` (true: the part follows), `round`, and `state` when it is no longer found |

Commands: `place_from_case`, `reverse_case_link`, `drop_case_link`, `settle_case_links`, `add_board_enclosure`, `edit_board_enclosure`, `add_board_cutouts` and `edit_board_cutouts`. Views: `board_case`, `case_upkeep`, `board_enclosure_preview` and
`board_cutouts_preview`, which are worked out apart from the window.

## How it works

- **`Carrier`** (`src/core/electronics/carrier.h`) is what a case needs to know of a board: outline, thickness, holes, the height above and below, ports and
  parts. It is made from the common form of a board, so all kinds of board look the same. Its z = 0 is the face that rests on the standoffs.
- **A board linked from KiCad** gives its own mounting holes; a screw goes through the middle of a slot. Its parts are not looked up in the circuit of the
  project, also when they are called the same. `take_link()` in `carrier.cpp` does this.
- **Jumpers** of a board are no parts of its circuit, but the lid leaves room for their wires and resistors (`height_of()` in `jumper_body.h`).
- **`enclosure_of()`** works out every piece, without geometry. The dialog and the step use the same answer, so the list cannot say something else than the case.
- **The walls** are the outline made larger by `grown_rim()`. Corners keep their middle, so their radius grows by the same amount. The pieces keep the names
  of the sides of the board, and a fillet on the case stays when the board changes its size.
- **The snap** is a lip under the lid with a ridge on each long side and a groove in the wall. The gap is that of the printer profile. The hooks of Snap fit
  are not used: they reach inwards, where the board is.
- **Openings for controls** (`src/core/electronics/cutouts.h`) start from the place and height of each switch in the `Carrier`. A line through the middle of the
  switch measures the shell: its inside and outside there give the height of the cap above the case. The same answer fills the list, the section and the step.
- **The section** is drawn by the dialog (`src/shell/cap_section.cpp`) from the last answer and the numbers in the fields, so it does not wait for the core.
- **The picture of a display** comes from `picture` in its part file: `width`, `height`, and `right` and `up` from the middle of the outline to the middle of the picture. The
  `Carrier` turns it with the part. Place from case uses the same middle. A part without `picture` is taken by its outline, as before, and projects with openings that were saved before
  this open unchanged.
- **The stick** is checked as its neck and the edge of its cap on circles around the height it turns at, against the edges of the opening.
- **The wall between two openings** is measured without their chamfers, so it is thinner at the surface.
- **The smallest wall** is two widths of the nozzle of the printer profile, 0.8 mm for a nozzle of 0.4 mm.
- **What the case is** (`src/core/electronics/case_links.h`): bodies with a step of Enclosure or Cutout for this board, and drawn bodies that cover a third of the board
  or more, seen from above. They count where they were drawn.
- **Following**: after each rebuild the shell asks `case_upkeep` whether a part or an opening is behind. If so, it sends `settle_case_links`, which joins the undo step
  before it. An opening follows a part by the `shift` of the plane its sketch lies on, so the dimensions in the sketch stay. When a sketch lies on a face that
  moves too, this takes a few rounds, at most eight.
- **Loops** are refused by `refuse_case_loop()` after every change, and not only by Place from case: it walks from each part over what its opening depends on.

## The Handheld sample

`data/starters/sample-handheld.json` is a list of commands that builds the project when a member opens it, as every built-in sample
([Recent projects, templates and samples](start-screen.md)).

| Part | What it is |
|---|---|
| Front shell | The case the controls are placed from. It has 11 openings and a window for the screen |
| Back shell | Screwed from behind with M3 × 30, with the pocket for a 2000 mAh battery |
| Caps | The ten button caps, loose pieces in one body |
| Display, 5 inch | A drawn part with the published outline of a 5 inch HDMI panel, 120.7 × 75.8 mm, and a picture of 108 × 64.8 mm ([drawing of the maker](https://files.waveshare.com/upload/4/4a/5inch_HDMI_LCD%265inch_HDMI_LCD_B_panel_dimension.pdf), checked 2027-01-01) |
| Board | S1 to S10, the stick RV1, the converter U1 (ADS1115) and the controller U2 (Raspberry Pi Zero 2 W), 16 nets, routed |

The settings `screen_width`, `screen_height`, `face_width`, `face_height`, `face_corner` and the places of the controls drive the sketches of the shells and of the board. The
face style is a set of two variants, Switch-like and Deck-like. All 11 controls follow their openings by Place from case, so a new setting moves opening, cap and part
together. Traces stay where they are, and the design check lists the connections to route again.

- The heights of U1 (5 mm) and U2 (12 mm) are assumed, because the library states none. Measure your modules with their headers.
- The opening of the stick, 22 mm, is assumed too: its data sheet does not give the tilt.
- U1 and U2 stay in place when the face changes. With a screen of 100 × 60 mm the Pi touches the back shell, and the interference check reports it.
- The battery is not wired: the library has no charger and no boost converter for it. The driver board of the display and its cables are not in the sample.
- The D-pad has four round caps with an opening each, not one cross.
- The outlines are drawn with arcs, not with Corner radii: a sketch with `set_corners` gives its arcs new IDs when a setting changes its size, and the body then loses its region.
- The file was written by a script that is not kept. Edit the file itself, and run `handheld_test` after it.

## Known limits

- One part takes its place from one opening. One opening follows one part, and only when it was cut from a sketch of its own. An opening made by Cutout for a
  part follows that part already.
- Openings that are not parallel to the board are not offered.
- The choice in the list of references is not kept with the project, and the outline of a single face is not offered.

- On a [board linked from KiCad](kicad-link.md), a part without a 3D model keeps 2 mm of room, its height counts as unknown and is named, and its ports are
  listed without an opening. Place from case is off there, as the board can only be changed in KiCad.
- A breadboard or stripboard is a drawing without a height. Type it as a Reference board.
- Ports are known for modules, typed boards and parts of the library that state them. A port without a height is listed and gets no opening.
- The case has one form: a floor, walls and a flat lid. It can be worked on further like any part.
- The hole spacing of the fans, 24 and 32 mm, is the value the requirement gives. Measure your fan.
- The library has no caps. Every size of a cap is typed, as a plain number and not as a formula.
- The data sheet of the analog stick in the library gives neither the height it turns at nor its full tilt. Without them the stick is not checked.
- On a curved or sloped shell the chamfer is cut from the highest place of the opening, so it is smaller elsewhere.
- A window for a display is a rectangle with sharp corners, and it has no ledge that holds the glass.
- No case and no cap was printed, and the Handheld sample was not built.

## Tests

| Test | Covers |
|---|---|
| `tests/core/library/enclosure_test.cpp` | `enclosure.*`: R-ELEC-026 and R-ELEC-027 C1 and C3 to C7 |
| `tests/core/kicad/linked_board_test.cpp` | `a_case_knows_its_holes_and_what_is_only_estimated`: a case around a board from KiCad |
| `tests/shell/viewport_enclosure_test.cpp` | The dialog with the mouse: TC-4 of R-ELEC-026 |
| `tests/core/library/cutouts_test.cpp` | `cutouts.*`: R-ELEC-027 C2 and C3, R-ELEC-028 C1 to C3 and C5 to C7, and TC-1 of R-ELEC-038 |
| `tests/shell/viewport_cutout_test.cpp` | Cutout with the mouse and keyboard: TC-3 of R-ELEC-027 and R-ELEC-028, windows for displays and the way to Measure my display |
| `tests/core/library/case_links_test.cpp` | `case_links.*`: TC-1 and TC-2 of R-ELEC-029, the outline and the stand-in |
| `tests/shell/viewport_case_place_test.cpp` | Outline, chip and Place from case with the mouse and keys: TC-3 of R-ELEC-029 |
| `tests/core/library/handheld_test.cpp` | `handheld.*`: TC-1 of R-ELEC-030, a larger screen and moved controls |
| `tests/shell/sample_gallery_test.cpp` | `theHandheldOpensAsACopy`: TC-2 of R-ELEC-030 |
| `tests/shell/screens/elec_modules.cpp` | The clauses of DLG-ELEC-03 and DLG-ELEC-04 |

## Revision history

| Version | Date | Change |
|---|---|---|
| 5 | 2027-01-01 | Windows for displays, around the picture (#124) |
| 4 | 2027-01-01 | The Handheld sample (#122) |
| 3 | 2027-01-01 | The outline of the case in Board view, and Place from case in both directions (#122) |
| 2 | 2027-01-01 | Cutout: openings for controls and ports in a drawn shell (#122) |
| 1 | 2027-01-01 | The page: the case, its lid, openings and vents (#122) |
