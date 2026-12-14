---
id: R-ELEC-016
title: Mill this board
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 16
source: [F-ELEC-2.C8, F-ELEC-2.AC9, F-ELEC-2.AC10, F-ELEC-2.AC11, SRC-16#p26, SRC-19#p25, SRC-21#p14, SRC-31]
requires: [R-ELEC-010]
constrained_by: [A-ELEC-1, A-CAM-1, A-CAM-3, A-UI-1]
design: [SCR-ELEC-02.E17, SCR-ELEC-02.E18, SCR-ELEC-02.S6, SCR-ELEC-02.S9]
hash: 33c500ad685b
---

C1: A-ELEC-1 MUST hand A-CAM-1 one snapshot of the board: per copper side the copper areas by net, the list of holes with position and diameter, the outline, the thickness, the rules, the bit and depth, and a revision hash of all of these.
C2: A-ELEC-1 MUST give the bottom copper in the board's own coordinates seen from the top, with the side named, so that only A-CAM-1 mirrors it for the flip.
C3: A-ELEC-1 MUST group the holes by diameter, smallest first, including the holes of jumper pads.
C4: A-UI-1 MUST create the milling job with one click: one setup for a single-sided board or two setups with registration pins for a double-sided one, on the project's PCB machine, and open the CAM tab on it.
C5: A-UI-1 MUST ask for one G-code file per side, with the tool changes inside it when the machine profile allows mid-job tool changes, and not split the job by tool itself.
C6: A-UI-1 MUST refuse to create the job while the design check has errors and list them, and ask for confirmation when connections are still open.
C7: A-ELEC-1 MUST draw each gap that A-CAM-1 reports as too narrow for the bit on the board, with the measured gap and the width needed, and remove the mark when a new snapshot no longer has it.
C8: A-ELEC-1 MUST mark the job as out of date as soon as the board's revision hash differs from the job's, and A-CAM-3 refuses to post a job that is out of date.
C9: A-UI-1 MUST offer Update job on a job that is out of date, which sends a new snapshot and keeps the job's own settings.
V1: The night light gives one setup with 12 holes of 0.9 mm and 30 of 1.0 mm and, on the Genmitsu, one G-code file; moving a part afterwards marks the job as out of date.
<!-- file: TC-1.md -->
---
id: TC-1
title: Night light snapshot
verifies: [C1, C3]
---

GoogleTest.
Given the stored night light on a 70 × 50 mm single-sided board, with the two pads of its later jumper placed as plain 0.9 mm pads, when the snapshot is taken, then it has copper on one side in 6 nets, 12 holes of 0.9 mm then 30 holes of 1.0 mm, an outline of 70 × 50 mm, thickness 1.6 mm, and clearance 0.4 mm.
<!-- file: TC-2.md -->
---
id: TC-2
title: Two sides and the revision mark
verifies: [C2, C8]
---

GoogleTest.
Given a double-sided board with a bottom pad at X 10, then the snapshot gives that pad X 10 and side bottom.
When the snapshot is taken twice, then the hashes are equal; when a part is moved by 0.1 mm, then they differ, the job is marked out of date, and posting returns `job_out_of_date`.
When only the silkscreen is changed, then the hash is the same.
<!-- file: TC-3.md -->
---
id: TC-3
title: One click (S9 step 12, S6 step 22)
verifies: [C4, C5, C6, C9]
---

Qt Test.
Given the clean night light and the Genmitsu profile with mid-job tool changes, when Mill this board is clicked, then the CAM tab shows one setup with four operations (isolation, 0.9 mm drills, 1.0 mm drills, outline), and posting writes exactly 1 file.
Given the double-sided handheld board, then there are two setups and posting writes 2 files.
Given a board with 1 clearance error, then no job is created and the error is listed; given 1 open connection, then a confirmation is asked.
When a part is moved and Update job is clicked, then the job is current again and a changed feed rate in it is kept.
<!-- file: TC-4.md -->
---
id: TC-4
title: Narrow gaps on the board
verifies: [C7]
---

GoogleTest.
Given a bit that needs 0.40 mm and a fixture report of a 0.28 mm gap at a known position, then the board lists one gap mark there with 0.28 and 0.40.
When the trace is moved and a new report has no gaps, then the list is empty.
<!-- file: TC-M1.md -->
---
id: TC-M1
title: The night light on the Genmitsu (stage gate)
verifies: [C1, C5]
---

Manual, on the space's Genmitsu, with a member who knows the machine.
Given the hand-routed night light, when its one file is dry-run in air and then milled on 70 × 50 mm single-sided board, then isolation, both drill sizes and the outline are cut in one run with tool changes, every trace is separate (measured with a multimeter), and the board lies on its 1:1 outline within 0.2 mm.
When it is soldered and plugged in, then the LED reacts to light and to the button.
<!-- file: prose.md -->
**Requirement.** Mill this board creates the milling job in one click and opens it in the CAM tab. The board side hands over a snapshot: the copper of each side, the holes grouped by diameter (jumper pads included), the outline, the thickness, the rules and bit, and a revision mark. The CAM side (F-CAM-8) makes the toolpaths from it.

- A single-sided board gives one setup, a double-sided board two, with registration pins for the flip.
- There is one G-code file per side. On a machine that can change tools mid-job, such as the Genmitsu with its bitsetter, the tool changes are inside that file.
- Design errors stop the job and are listed. Open connections only ask for confirmation.
- A gap too narrow for the bit is marked on the board with its width, so it can be fixed there.
- After any edit to the board, the job is marked as out of date and cannot be posted. Update job sends the new board and keeps the job's settings.

For the night light the operations are isolation, 0.9 mm drills (12 holes), 1.0 mm drills (30 holes), and the outline last.

**Rationale.** SRC-21#p14 writes one file per tool change. The developer's note SRC-31 replaces this: the Genmitsu's own controller changes tools mid-job and its bitsetter restores Z, so one file per side is enough, as SRC-16#p26 also says. An out-of-date job that could still be posted would mill the wrong board. Toolpaths, simulation and posting belong to the CAM requirements.

**Verification.** Core tests check the snapshot of both tutorial boards and the revision mark. A shell test clicks the button and reads the job. The stage gate is a milled night light.
