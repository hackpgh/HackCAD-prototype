---
id: R-CAM-028
title: One-page setup sheet
status: active
version: 0.2.0
rev: 0
page: REQ.CAM
slot: reqs
order: 28
source: [F-CAM-5.AC6, F-CAM-5.C7, F-CAM-1.C5]
constrained_by: [A-DRW-1, A-CAM-3]
design: [SCR-CAM-04.E1, SCR-CAM-04.E2, SCR-CAM-04.E3, SCR-CAM-04.E4, SCR-CAM-04.E5, SCR-CAM-04.E6, SCR-CAM-04.E7, SCR-CAM-04.S1, SCR-CAM-04.S2]
requires: [R-CAM-026, R-CAM-027, R-CAM-018]
hash: 65843ad3d512
pins: [specification@0.21.4]
---

C1: A-DRW-1 MUST make a sheet with the project, the machine, the file names, the blank, the zero marked on a picture of the blank, the numbered steps, the flip sentence, the bits with drawer, speed and stick-out, and the run times.
C2: A-DRW-1 MUST state how much free space is needed from zero in +X, -X, +Y, -Y, +Z and -Z, with the note that HackCAD cannot check where the blank sits on the machine.
C3: A-DRW-1 MUST include the safety check: eye and ear protection, clamps clear of the path, emergency stop within reach, another person present for a first run, and for a spindle switched by hand, when to switch it.
C4: A-DRW-1 MUST describe the steps for the file mode that was posted, including when Z is touched off or measured again.
C5: A-DRW-1 MUST mark a sheet for dry-run files with DRY RUN.
C6: A-DRW-1 MUST NOT print a sheet for a job that cannot be posted.
C7: A-DRW-1 MUST fit two setups and eight bits on one Letter or A4 page at a text size of at least 9 pt.
C8: A-DRW-1 MUST number the pages if more are needed.
V1: Someone who has not seen the screen can run both sides from the sheet.
<!-- file: TC-1.md -->
---
id: TC-1
title: The router table's sheet
verifies: [C1, C2, C3, C7, C8]
---

**Runner.** GoogleTest (core)

**Given** the posted two-setup job with a 21 x 15 in blank zeroed at the top front-left corner, and cuts to -25.05 mm at the pins.

**When** the PDF is made in Letter.

**Then** one page holds both file names, the four bits with drawers, the flip sentence, every line of the safety check, and a need for at least 21 in in +X, 15 in in +Y and 25.05 mm in -Z.
<!-- file: TC-2.md -->
---
id: TC-2
title: File modes and dry run
verifies: [C4, C5, C6]
---

**Runner.** GoogleTest (core)

**Given** a three-bit dry run on a bitsetter machine and on a one-file-per-bit machine.

**When** both sheets are made.

**Then** the first says that the machine measures each bit, the second lists three files with "touch off Z" before each, and both carry DRY RUN.
<!-- file: TC-3.md -->
---
id: TC-3
title: Not ready to run
verifies: [C5, C6]
---

**Runner.** GoogleTest (core)

**Given** a job with a gouge.

**When** its sheet is printed.

**Then** printing is refused, and the preview carries NOT READY TO RUN.
<!-- file: TC-M1.md -->
---
id: TC-M1
title: Another member follows it
verifies: [C1, C4]
---

**Runner.** manual, on the machine

**Given** the printed sheet, a dry run and a member who has not seen the job.

**When** they carry out the steps.

**Then** the blank, the zero, the flip and the order of the files are right without questions.
<!-- file: prose.md -->
**Requirement.** A printed page goes to the machine with the files. It is made from the same data as the files, so the two cannot disagree.

- The drawing engine must make a sheet with the project, the machine, the file names, the blank, the zero marked on a picture of the blank, the numbered steps, the flip sentence, the bits with drawer, speed and stick-out, and the run times.
- The drawing engine must state how much free space is needed from zero in +X, -X, +Y, -Y, +Z and -Z, with the note that HackCAD cannot check where the blank sits on the machine.
- The drawing engine must include the safety check: eye and ear protection, clamps clear of the path, emergency stop within reach, another person present for a first run, and for a spindle switched by hand, when to switch it.
- The drawing engine must describe the steps for the file mode that was posted, including when Z is touched off or measured again.
- The drawing engine must mark a sheet for dry-run files with DRY RUN, and must not print a sheet for a job that cannot be posted.
- The drawing engine must fit two setups and eight bits on one Letter or A4 page at a text size of at least 9 pt, and must number the pages if more are needed.

**Rationale.** The sheet "carries the whole procedure to the machine on one page" (SRC-20#p28). The free space matters because software can check the size of a job but not its position. The text size and the limit of eight bits are assumed.

**Verification.** GoogleTest reads the generated PDF's text. A manual test has another member follow the sheet. Someone who has not seen the screen can run both sides from the sheet.
