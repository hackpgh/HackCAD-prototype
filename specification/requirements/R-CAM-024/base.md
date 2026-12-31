---
id: R-CAM-024
title: Motion rules in every G-code file
status: active
version: 0.2.0
rev: 0
page: REQ.CAM
slot: reqs
order: 24
source: [F-CAM-5.C1, F-CAM-5.C6, F-CAM-5.AC1]
constrained_by: [A-CAM-3, A-PROF-1]
design: [DLG-CAM-03.E6, DLG-CAM-03.E7, DLG-CAM-03.S4, DLG-CAM-03.S5]
requires: [R-CAM-023]
hash: 79191250ccc1
pins: [specification@0.21.4]
---

C1: A-CAM-3 MUST write the units (G21 for mm, G20 for inches), absolute distance (G90), the XY plane (G17), feed per minute (G94) and the work offset before the first movement.
C2: A-CAM-3 MUST NOT switch units within a file.
C3: A-CAM-3 MUST write numbers with a full stop as the decimal sign, without exponents or separators, whatever the computer's language is, with 3 decimals in mm and 4 in inches.
C4: A-CAM-3 MUST set the safe height to 10 mm above the highest point of the stock and the workholding.
C5: A-CAM-3 MUST refuse to post when that height does not fit the machine's Z travel together with the deepest cut.
C6: A-CAM-3 MUST make the first movement of a file, and the first after every bit change, a movement in Z alone to the safe height.
C7: A-CAM-3 MUST write a rapid movement in X or Y only at or above the safe height.
C8: A-CAM-3 MUST lower the tool at rapid speed to no less than 2 mm above the stock's highest point at that place.
C9: A-CAM-3 MUST use the plunge feed below that point.
C10: A-CAM-3 MUST start the spindle at the operation's speed and wait at least 3 s before any movement below the safe height.
C11: A-CAM-3 MUST write a feed with the first cutting movement after every start or bit change.
C12: A-CAM-3 MUST end every file with a move to the safe height, the spindle stopped and the end of program.
C13: A-CAM-3 MUST NOT move to a home or machine position.
C14: A-CAM-3 MUST NOT write G28, G30, G53, G92, G10 or any tool length command (G43, G43.1, G49) itself; such commands may only come from the machine's template.
C15: A-CAM-3 MUST apply the profile's axis directions and scales to every coordinate.
C16: A-CAM-3 MUST swap G2 and G3 when an odd number of the axes in the arc's plane is reversed.
C17: A-CAM-3 MUST write arcs as straight moves within 0.005 mm when the scales of those two axes differ.
C18: A-CAM-3 MUST read its finished text back with a separate interpreter, treating the template's bit-change and probe blocks as unknown movement after which the position must be stated again.
C19: A-CAM-3 MUST write no file when any position differs from the plan by more than 0.01 mm, when a coordinate is beyond the checked extent, or when the text breaks any of this requirement's rules of movement.
C20: A-CAM-3 MUST write all files of a post or none, replacing existing files only after the member agrees.
C21: A-UI-1 MUST propose the space's CNC folder for saving and let the member choose another.
V1: An independent reader of any posted file finds no rapid movement below the safe height except straight up or down, and ends with the spindle off.
<!-- file: TC-1.md -->
---
id: TC-1
title: Shape of a file
verifies: [C1, C2, C3, C10, C11, C12, C13]
---

**Runner.** GoogleTest (core)

**Given** the router table job on a mm profile, run with the computer's language set to German.

**When** it is posted.

**Then** G21, G90, G17, G94 and the work offset come before the first movement, 9.525 is written as 9.525, there is no comma or exponent in a number, the first cut has a feed after a spindle start and a wait of 3 s or more, and the file ends with the safe height, M5 and the end of program.
<!-- file: TC-2.md -->
---
id: TC-2
title: Inches
verifies: [C1, C2, C3]
---

**Runner.** GoogleTest (core)

**Given** the same job on an inch profile.

**When** it is posted.

**Then** the file holds G20 only, the pocket's depth reads -0.3750, and the interpreter's path equals the mm file's within 0.01 mm.
<!-- file: TC-3.md -->
---
id: TC-3
title: No room for the safe height
verifies: [C4, C5]
---

**Runner.** GoogleTest (core)

**Given** 60 mm thick stock with a 20 mm high clamp and a through cut, on a machine with 76 mm of Z travel.

**When** it is posted.

**Then** it is refused, and the needed 90.5 mm and the available 76 mm are named.
<!-- file: TC-4.md -->
---
id: TC-4
title: Up before across
verifies: [C6, C7, C8, C9]
---

**Runner.** GoogleTest (core)

**Given** a job with clamps 25 mm above the stock and three pockets.

**When** the file is read by the interpreter.

**Then** the first move is in Z alone to 35 mm, every rapid in X or Y is at 35 mm or higher, and no rapid ends less than 2 mm above the stock.
<!-- file: TC-5.md -->
---
id: TC-5
title: No hidden offsets
verifies: [C14]
---

**Runner.** GoogleTest (core)

**Given** the files of every fixture job, with a template that holds none of the listed commands.

**When** they are searched.

**Then** none holds G28, G30, G53, G92, G10, G43, G43.1 or G49.
<!-- file: TC-6.md -->
---
id: TC-6
title: Reversed axis
verifies: [C15, C16, C17]
---

**Runner.** GoogleTest (core)

**Given** a circle cut clockwise at (50, 30), on a profile with X reversed, one with X and Y reversed, and one with an X scale of 1.02.

**When** each is posted.

**Then** X reversed gives G3 centred on X -50; both reversed gives G2 centred on (-50, -30); the scaled one has no G2 or G3, and its points lie on the stretched circle within 0.005 mm.
<!-- file: TC-7.md -->
---
id: TC-7
title: A faulty writer
verifies: [C18, C19]
---

**Runner.** GoogleTest (core)

**Given** a writer that is made to drop a minus sign, swap units, or leave out a retract.

**When** a clean job is posted with each fault.

**Then** no file is written, and the report names the line that differs.
<!-- file: TC-8.md -->
---
id: TC-8
title: All or nothing
verifies: [C20]
---

**Runner.** GoogleTest (core)

**Given** a post of two files into a folder that becomes full after the first, and then into one that holds an older file of the same name.

**When** both are posted.

**Then** the first leaves no new file; the second asks first, and the old file is intact when the member cancels.
<!-- file: TC-9.md -->
---
id: TC-9
title: Where files go
verifies: [C21]
---

**Runner.** Qt Test (shell)

**Given** a space setting that names a CNC folder.

**When** a clean job is posted there, and then to a folder that the member chooses.

**Then** the dialog starts at the space's folder, and lists the saved names with Open folder each time.
<!-- file: TC-M1.md -->
---
id: TC-M1
title: First file on the Shapeoko
verifies: [C6, C7, C12, C13]
---

**Runner.** manual, on the machine

**Given** the posted router table dry run, the machine zeroed on a blank, the bit out of the collet, and a second person at the emergency stop.

**When** setup A's file is run.

**Then** the spindle head goes up first, crosses only at the safe height, and ends raised with the spindle off.
<!-- file: prose.md -->
**Requirement.** Every file, for every machine, follows the same rules of movement: it states its units first, it goes up before it goes across, it never crosses the blank at rapid speed unless it is clear of everything, and it ends with the spindle off and the bit raised. The finished text is read back and compared with the plan before it is saved.

- The G-code post must write the units (G21 for mm, G20 for inches), absolute distance (G90), the XY plane (G17), feed per minute (G94) and the work offset before the first movement, and must not switch units within a file.
- The G-code post must write numbers with a full stop as the decimal sign, without exponents or separators, whatever the computer's language is, with 3 decimals in mm and 4 in inches.
- The G-code post must set the safe height to 10 mm above the highest point of the stock and the workholding, and must refuse to post when that height does not fit the machine's Z travel together with the deepest cut.
- The G-code post must make the first movement of a file, and the first after every bit change, a movement in Z alone to the safe height.
- The G-code post must write a rapid movement in X or Y only at or above the safe height.
- The G-code post must lower the tool at rapid speed to no less than 2 mm above the stock's highest point at that place, and must use the plunge feed below that point.
- The G-code post must start the spindle at the operation's speed and wait at least 3 s before any movement below the safe height, and must write a feed with the first cutting movement after every start or bit change.
- The G-code post must end every file with a move to the safe height, the spindle stopped and the end of program, and must not move to a home or machine position.
- The G-code post must not write G28, G30, G53, G92, G10 or any tool length command (G43, G43.1, G49) itself; such commands may only come from the machine's template.
- The G-code post must apply the profile's axis directions and scales to every coordinate, must swap G2 and G3 when an odd number of the axes in the arc's plane is reversed, and must write arcs as straight moves within 0.005 mm when the scales of those two axes differ.
- The G-code post must read its finished text back with a separate interpreter, treating the template's bit-change and probe blocks as unknown movement after which the position must be stated again, and must write no file when any position differs from the plan by more than 0.01 mm, when a coordinate is beyond the checked extent, or when the text breaks any of this requirement's rules of movement.
- The G-code post must write all files of a post or none, replacing existing files only after the member agrees.
- The app window must propose the space's CNC folder for saving and let the member choose another.

**Rationale.** The sources ask for posting to be safe without naming each rule, so the rules are written out here. A comma in place of a full stop, a file in the wrong units, or an arc that turns the wrong way after an axis is flipped are known ways to crash a machine. Reading the file back guards against errors in the writer itself (SRC-29#p7 asks for comparison with a reference simulator). **Assumed:** the 10 mm and 2 mm heights, the 3 s waits and the 0.01 mm comparison.

**Verification.** GoogleTest posts a range of jobs and inspects the text with the separate interpreter; a faulty writer is simulated to show that nothing is saved. The manual test runs the first file in air. An independent reader of any posted file finds no rapid movement below the safe height except straight up or down, and ends with the spindle off.
