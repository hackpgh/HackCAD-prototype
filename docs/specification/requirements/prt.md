---
title: "Requirements: 3D printing"
spec_version: 0.21.2
status: draft
updated: 2026-12-27
page_id: REQ.PRT
---

# Requirements: 3D printing

### R-PRT-001 — Printer profiles and the two that ship

**Requirement.** A printer profile is a data file. It holds the printer's name, build volume (X × Y × Z in mm), nozzle diameter, number of filament slots, clearances, and where each number came from. Two ship with the app: **Prusa MK4**, 250 × 210 × 220 mm, one slot; and **Bambu P1S + AMS**, 256 × 256 × 256 mm, four slots. Both have a 0.4 mm nozzle. A file with a missing or impossible value (a size of 0, or a slot count outside 1–16) is skipped with a message that names the file and the field; the other profiles still load. The project remembers which printer was chosen, and choosing one can be undone. A space adds printers in the `printers` folder of its shared folder, and a member's own copies are kept in `printers` of their profile folder (on this computer while they have none); a file with the ID of a shipped or shared profile takes its place in the list.

**Rationale.** Space admins can add a printer by adding a file. The 250 × 210 mm bed is from SRC-25#p6 and the four slots from SRC-24#p22. The MK4 height, the P1S volume and the nozzle sizes are not in the sources: verify them against the makers' published specifications before release. The 16-slot limit is assumed (four AMS units of four).

**Verification.** GoogleTest loads the shipped files and broken copies of them; Qt Test drives the printer picker.

---

### R-PRT-002 — Printer clearances by name

**Requires:** R-PRT-001

**Requirement.** Every printer has five gaps, usable by name in any number field:

| Name | Preset | Value | For |
|---|---|---|---|
| `printer.press` | Tight | 0.05 mm smaller on the diameter | press fits, such as a bearing |
| `printer.slip` | Normal | 0.2 mm per side | sliding fits |
| `printer.run` | — | 0.22 mm per side | running fits, such as a shaft that turns (R-FEAT-023) |
| `printer.hinge` | Loose | 0.4 mm per side | hinges and springs printed in place |
| `printer.clear` | — | 0.25 mm per side | parts that drop in, such as a bin in its baseplate |

`printer.nozzle` is also available. They are read-only inside a project; when the printer or its gaps change, everything that uses them follows. Without a printer, the field says "No printer is chosen" and keeps its last value. Gaps are changed in the printer profile, between 0 and 2 mm; changing a shipped or shared profile makes the member's own copy, which then replaces it in the member's list; only the gaps that changed are marked edited, with the date. Each value remembers whether it is the default, was edited, or came from a test fit.

**Rationale.** The values come from the tutorials: 0.2 (SRC-19#p15, SRC-27#p7), 0.25 (SRC-25#p7), 0.4 print-in-place (SRC-24#p9), and a 22 mm bearing in a 21.95 mm bore (SRC-27#p15). The sources name `printer.slip`, `printer.press`, `printer.clear` and `printer.nozzle`; the name `printer.hinge`, the `printer.run` value and the 0–2 mm range are assumed. The bearing value is a difference in diameter; the others are per side.

**Verification.** GoogleTest evaluates expressions against two profiles; Qt Test edits a value in the dialog.

---

### R-PRT-003 — Bed check

**Requires:** R-PRT-001

**Requirement.** Every body that is printed is compared with the printer's build volume, as it is modelled and turned a quarter turn if that helps. Bodies that are cut, bought or only references are not. If it fits, the status bar says so, for example "fits the Prusa MK4 (250 × 210)". If not, it says which direction is too long and by how much, outlines the body in red, and offers Split for printing and Orient (Orient comes in a later version); with several bodies too big, the line names the first and counts the others ("· 2 more do not fit"); if standing it another way would do, it says "fits if turned". The check runs again after each change to a body or the printer, once the model is rebuilt. Without a printer it asks for one, and clicking the line opens the printer picker. The line is in the status bar of 3D print projects only.

**Rationale.** The member should learn this while the part grows, not at the printer (SRC-25#p6). The comparison allows 0.01 mm of rounding (assumed). A body that would only fit diagonally is reported as too big; members can turn it by hand in the slicer.

**Verification.** GoogleTest on boxes of known size; Qt Test for the status line.

---

### R-PRT-004 — Filament slot per body and face

**Requires:** R-PRT-001

**Requirement.** Every body has a filament slot, starting at slot 1. A face can have its own slot, which wins over the body's for that face only. The slot stays on its face when the model is edited; if the face disappears, its slot is no longer drawn and the Print tab names the body in its notes. The file keeps the slot, so an undo that brings the face back brings its colour back too; a face found again only by a guess keeps its body's colour until it is clicked again. Changing to a printer with fewer slots loses nothing: the body is marked "slot 3 is not on this printer". On the Print tab everything is drawn in its slot's colour. Members assign a slot by dragging a filament onto a body (with Shift held, onto the face under the pointer), picking a slot in the body's right-click menu, or pressing the slot's number with the body selected in the Bodies list. The number keys of the 3D view stay the standard views, so the keys assign slots only in the list. Each way is one step to undo.

**Rationale.** Colour on faces lets embossed text print in black on a silver body without a separate part (SRC-24#p22). Faces need persistent names so that an edit does not recolour the wrong one. Starting at slot 1 is assumed.

**Verification.** GoogleTest for storage and rebuild, Qt Test for the three ways to assign.

---

### R-PRT-005 — Filament list with grams

**Requires:** R-PRT-004

**Requirement.** The Filaments list has one row per slot of the printer. The member sets the material (PLA, PETG, ABS, ASA or TPU) and the colour; a new project starts with white PLA. Each row shows about how many grams the project needs. The estimate assumes walls 1.2 mm thick and 15 % infill: the volume of a 1.2 mm skin (never more than the whole volume), plus 15 % of what is inside, times the material's density and the quantity. A body counts wholly in its own slot, even if a face has another colour. Until the member chooses a quantity, a body is printed as often as its part is placed in Assembly, and at least once: a foot placed four times is printed four times. A quantity that the member chose stays, and the panel says beside it how many Assembly needs. Totals read "about 34 g", or "under 1 g". On a printer with one slot, using several colours shows a note that bodies are grouped by colour on separate plates.

**Rationale.** The Print tab arranges what the member wants to print now, so a chosen number wins; the number to start from is the one that finishes the project, because a newcomer who placed four feet expects four. A printed part that is not placed stays with one, so that a test piece does not vanish from the plates. The number is for knowing whether a spool will do (SRC-24#p22); the slicer gives the exact one. The wall and infill figures are assumed, as common slicer defaults. Densities are not in the sources: PLA 1.24, PETG 1.27, ABS 1.04, ASA 1.07 and TPU 1.21 g/cm³ are the starting values, to verify against filament makers' data sheets.

**Verification.** GoogleTest on solids with known volume and area.

---

### R-PRT-006 — Orientation candidates side by side

**Requires:** R-PRT-001, R-PRT-007

**Requirement.** For a body, HackCAD proposes up to six ways to lie on the bed: flat sides on which it would stand without tipping, leaving out those that do not fit the printer or look the same. Each shows its height, how much area would need support, and its surface finish. Finish depends on gentle slopes, which print as visible steps: less than 5 % of the surface is "smooth", 5–20 % "fair", more is "rough". The recommended one needs the least support; ties go to the better finish, then the larger flat area, then the lower height, and one sentence says which of these decided. A body without a flat side gets its three most stable positions and the note "No flat side". The member can also click any flat face. Their choice is kept when the part is edited or packed. Results for a normal body (up to 100,000 triangles) appear within 2 seconds.

**Rationale.** Comparing is how members learn (UF-62, SRC-15#p28). The sources give no numbers for finish, number of candidates or time: the limits here are assumed and can be tuned after the first usability session.

**Verification.** GoogleTest on solids whose best side is known.

---

### R-PRT-007 — Support check

**Requires:** R-PRT-001

**Requirement.** The check looks for surfaces that face down at more than 45° from vertical, and shows them red and hatched. A surface at exactly 45° is fine; half a degree of tolerance avoids false alarms from rounding. Surfaces lying on the bed do not count, nor do specks under 1 mm². The result reads "Supports: none needed" or "Supports needed: 2 areas". Where an overhang sits above another part of the same body, the note suggests tree supports, because ordinary ones would scar the surface below. A printer profile can set another angle.

**Rationale.** 45° is the tutorials' rule (SRC-24#p23), and the bin's 45° label tab must pass (SRC-25#p10). Tree supports under an inner ledge come from SRC-19#p23. The 0.5°, 0.05 mm and 1 mm² tolerances are assumed. Short bridges that a printer can span are still marked: the slicer decides.

**Verification.** GoogleTest on wedges with exact angles; Qt Test for the message and the hatching.

---

### R-PRT-008 — Plate packing by quantity

**Requires:** R-PRT-003, R-PRT-004, R-PRT-006

**Requirement.** Pack places every copy of every printed body on as many plates as needed. Bodies stay 5 mm apart and 5 mm from the edge of the bed; a body that only fits without that edge may use it. Larger bodies go first, and a new plate starts only when a body fits none of the plates already begun. Bodies are turned about the vertical but never tipped: they keep the chosen side down, or the recommended one if none was chosen. Plates are kept to one material; on a printer with one slot, also to one colour. With variants, the quantities of the variant table are used. A body that is too big is left off and listed with the reason. Packing the same parts twice gives the same plates. If a part changes later, or is placed once more in Assembly, the plates are shown as out of date until packed again. A hundred bodies take at most 5 seconds.

**Rationale.** Packing by quantity is in SRC-25#p16, grouping by material in SRC-27#p23. SRC-25 shows three plates for its set of seven bodies; a tighter packing may need fewer, so the rule is "at most three". Distances and the time limit are assumed.

**Verification.** GoogleTest with sets of boxes; the checks measure the plates and do not depend on a particular layout.

---

### R-PRT-009 — The Print tab

**Requires:** R-PRT-003, R-PRT-005, R-PRT-006, R-PRT-008

**Requirement.** The Print tab brings the printing tools together: the chosen printer, what is loaded in its slots, the bodies to print with how many of each, and the plates. Its tools are Orient, Supports, Pack (Auto, or Pack variants) and Export 3MF. A tool that cannot be used is grey and says why, for example "Pick a printer first". Each body has a quantity from 1 to 999. To print none of a body, change its process. Without anything to print, the tab says so and leads back to Model. A body selected in Model is still selected here, and is shown on its plate.

**Rationale.** Printing has its own plates and exports, so it is a workspace of its own (SRC-16#p33). When the tab appears is settled by F-TYPE-3. The highest quantity is assumed.

**Verification.** Qt Test.

## Revision history

| Version | Date | Change |
|---|---|---|
| 0.21.2 | 2026-12-27 | as built (#74): the process of every body with its chip, menu and filter, which bodies count in which output, and the export by process |
| 0.21.0 | 2026-12-25 | as built (#49): a filament dropped with Shift colours a face, the slot keys work in the Bodies list, the menu names a slot by number and material, a lost face's slot is no longer drawn and the Print tab names the body; the lists stand in the right panel for now |
| 0.20.1 | 2026-12-20 | as built (#48): printer profiles in layers (shipped, space, member), the gap message 'No printer is chosen', the bed check of every body in the status bar of 3D print projects, Orient to come, five clearance rows in the picker |
| 0.2.0 | 2026-12-14 | Page created |
| 0.21.0 | 2026-12-25 | as built (#49): a filament dropped with Shift colours a face, the slot keys work in the Bodies list, the menu names a slot by number and material, a lost face's slot is no longer drawn and the Print tab names the body; the lists stand in the right panel for now |
| 0.20.1 | 2026-12-20 | as built (#48): printer profiles in layers (shipped, space, member), the gap message 'No printer is chosen', the bed check of every body in the status bar of 3D print projects, Orient to come, five clearance rows in the picker |
| 0.2.0 | 2026-12-14 | Page created |
