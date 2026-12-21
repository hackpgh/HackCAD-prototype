---
id: R-PRT-001
title: Printer profiles and the two that ship
status: active
version: 0.2.0
rev: 0
page: REQ.PRT
slot: reqs
order: 1
source: [F-PRT-1.C1, F-PRT-1.C2, F-PRT-1.AC1, F-PRT-1.AC2]
constrained_by: [A-PROF-1, A-UI-1, A-DOC-1, M-PRT-1]
design: [DLG-PRINT-01.E1, DLG-PRINT-01.E2, DLG-PRINT-01.S1, DLG-PRINT-01.E5, DLG-PRINT-01.I1, DLG-PRINT-01.I2, DLG-PRINT-01.I3, DLG-PRINT-01.A1]
hash: d560cc7d6a2c
pins: [specification@0.12.6]
---

C1: A-PROF-1 MUST load a printer profile with these fields: id, name, build volume X × Y × Z in mm, nozzle diameter in mm, number of filament slots, clearances, and the source of each number.
C2: A-PROF-1 MUST ship a profile "Prusa MK4" with build volume 250 × 210 × 220 mm, nozzle 0.4 mm and 1 slot.
C3: A-PROF-1 MUST ship a profile "Bambu P1S + AMS" with build volume 256 × 256 × 256 mm, nozzle 0.4 mm and 4 slots.
C4: A-PROF-1 MUST reject a profile in which a field is missing, a build dimension or the nozzle is not greater than 0, or the slot count is outside 1–16, with an error naming the file and the field, and MUST still load the other profiles.
C5: A-DOC-1 MUST store the chosen printer's id in the document; a new document in a 3D print project has none until the member chooses.
C6: A-UI-1 MUST list every loaded profile with its name, bed size and number of slots, and apply the chosen one as one undoable step.
V1: The two shipped profiles load with exactly these numbers, a broken one is named and skipped, and the choice survives save and open.
<!-- file: TC-1.md -->
---
id: TC-1
title: The shipped profiles have the right numbers
verifies: [C1, C2, C3]
---

GoogleTest.

**Given** the profiles shipped with the app,
**when** they are loaded,
**then** there are two; "Prusa MK4" has build volume 250 × 210 × 220, nozzle 0.4, 1 slot; "Bambu P1S + AMS" has 256 × 256 × 256, nozzle 0.4, 4 slots; and every number has a non-empty source.
<!-- file: TC-2.md -->
---
id: TC-2
title: A broken profile is named and skipped
verifies: [C4]
---

GoogleTest.

**Given** a folder with the MK4 profile and three copies: one without `nozzle`, one with build X = 0, one with 17 slots,
**when** the folder is loaded,
**then** one profile loads and three errors are returned, each with its file name and `nozzle`, `build_volume.x` and `slots`.
<!-- file: TC-3.md -->
---
id: TC-3
title: The chosen printer is kept and can be undone
verifies: [C5, C6]
---

Qt Test.

**Given** a new 3D print project without a printer,
**when** the test opens the picker, reads the cards, chooses "Prusa MK4", saves, closes and opens the project,
**then** the cards read "250 × 210 × 220 mm · 1 slot" and "256 × 256 × 256 mm · 4 slots", the project has the MK4, and Undo directly after choosing leaves it with none.
<!-- file: TC-M1.md -->
---
id: TC-M1
title: Profiles match the real printers
verifies: [C2, C3]
---

Manual, at HackPGH, before release 0.1.

Compare both profiles with the makers' specification pages, then print a 245 × 205 mm one-layer rectangle on the MK4 and a 250 × 250 mm one on the P1S. Both must finish on the bed. Record any reserved area of the P1S bed and correct the profile if needed.
<!-- file: prose.md -->
**Requirement.** A printer profile is a data file. It holds the printer's name, build volume (X × Y × Z in mm), nozzle diameter, number of filament slots, clearances, and where each number came from. Two ship with the app: **Prusa MK4**, 250 × 210 × 220 mm, one slot; and **Bambu P1S + AMS**, 256 × 256 × 256 mm, four slots. Both have a 0.4 mm nozzle. A file with a missing or impossible value (a size of 0, or a slot count outside 1–16) is skipped with a message that names the file and the field; the other profiles still load. The project remembers which printer was chosen, and choosing one can be undone.

**Rationale.** Space admins can add a printer by adding a file. The 250 × 210 mm bed is from SRC-25#p6 and the four slots from SRC-24#p22. The MK4 height, the P1S volume and the nozzle sizes are not in the sources: verify them against the makers' published specifications before release. The 16-slot limit is assumed (four AMS units of four).

**Verification.** GoogleTest loads the shipped files and broken copies of them; Qt Test drives the printer picker.
