---
id: R-CAM-027
title: Dry run on by default for a first job
status: active
version: 0.2.0
rev: 0
page: REQ.CAM
slot: reqs
order: 27
source: [F-CAM-5.AC3, F-CAM-5.AC7, F-CAM-5.C4]
constrained_by: [A-CAM-3, A-PROF-1]
design: [DLG-CAM-03.E4, DLG-CAM-03.E8, DLG-CAM-03.I2, DLG-CAM-03.A2, UXR-CAM-001.C1, UXR-CAM-001.V1, SCR-CAM-04.E1]
requires: [R-CAM-024]
hash: d47ae3aa8b7a
pins: [specification@0.21.4]
---

C1: A-CAM-3 MUST raise every Z coordinate of a dry run by one fixed amount: the deepest cut, plus the height of the highest workholding above the stock, plus 10 mm, so that the lowest point is at least 10 mm above both.
C2: A-CAM-3 MUST NOT write any spindle start in a dry run.
C3: A-CAM-3 MUST tell the member to leave the spindle off where it is switched by hand.
C4: A-CAM-3 MUST keep the bit changes, the X and Y movements and the feeds of the real job in a dry run.
C5: A-CAM-3 MUST start a dry-run file with the comment DRY RUN.
C6: A-CAM-3 MUST end a dry-run file's name with -DRYRUN.
C7: A-PROF-1 MUST keep, for each member and each machine, whether a dry run has been confirmed.
C8: A-PROF-1 MUST turn dry run on by default until that member has confirmed one there.
C9: A-PROF-1 MUST forget the confirmation when the machine's travel, axis directions, scales, units, file mode or template change.
C10: A-CAM-3 MUST apply all posting checks to a dry run, including the Z travel from the zero point up to the raised safe height.
C11: A-CAM-3 MUST refuse a dry run that does not fit, with both values.
C12: A-UI-1 MUST ask before a first job is posted with dry run off, with Keep dry run as the default answer.
C13: A-UI-1 MUST NOT let Enter or Escape choose to cut.
V1: The lowest point of a dry run's path is 10 mm above the blank, and no command starts the spindle.
<!-- file: TC-1.md -->
---
id: TC-1
title: Heights
verifies: [C1, C2, C3, C4, C5, C6]
---

**Runner.** GoogleTest (core)

**Given** a job with cuts down to -19.55 mm and clamps 25 mm above the stock.

**When** it is posted as a dry run and as a real job.

**Then** every Z is 54.55 mm higher, the lowest is +35 mm, X, Y, feeds and changes are the same, there is no M3 or M4, the first comment reads DRY RUN and the name ends with -DRYRUN.
<!-- file: TC-2.md -->
---
id: TC-2
title: When it is on
verifies: [C7, C8, C9]
---

**Runner.** GoogleTest (core)

**Given** a member who has never posted to the Shapeoko, and a second member who has confirmed a dry run there.

**When** both open the dialog; the second then chooses another machine; then the Shapeoko's travel is edited.

**Then** dry run is on, off, on, and on again.
<!-- file: TC-3.md -->
---
id: TC-3
title: No room to raise
verifies: [C10, C11]
---

**Runner.** GoogleTest (core)

**Given** a job with a 40 mm deep cut and clamps of 25 mm on a machine with 76 mm of Z travel, whose real job needs 75 mm and fits.

**When** it is posted as a dry run.

**Then** it is refused with the needed 110 mm and the available 76 mm, and neither the dry run nor the real job is written.
<!-- file: TC-4.md -->
---
id: TC-4
title: Not by accident
verifies: [C12, C13]
---

**Runner.** Qt Test (shell)

**Given** a first job with the dialog open.

**When** dry run is turned off, and Enter and then Escape are pressed at the question.

**Then** both keep the dry run; only clicking Cut for real turns it off.
<!-- file: TC-M1.md -->
---
id: TC-M1
title: In air at the space
verifies: [C1, C2, C3]
---

**Runner.** manual, on the machine

**Given** a dry run of the router table on the Shapeoko with a blank fixed and a second member present.

**When** it is run from start to end.

**Then** the bit stays at least 10 mm above the blank and the clamps all the time, the spindle does not turn, and the shape of the path is recognisable.
<!-- file: prose.md -->
**Requirement.** A dry run is the real job, raised so far that the bit only cuts air, with the spindle off. It stays on by default until the member has said that a dry run went well on that machine.

- The G-code post must raise every Z coordinate of a dry run by one fixed amount: the deepest cut, plus the height of the highest workholding above the stock, plus 10 mm, so that the lowest point is at least 10 mm above both.
- The G-code post must not write any spindle start in a dry run, and must tell the member to leave the spindle off where it is switched by hand.
- The G-code post must keep the bit changes, the X and Y movements and the feeds of the real job in a dry run.
- The G-code post must start a dry-run file with the comment DRY RUN, and must end a dry-run file's name with -DRYRUN.
- The profile store must keep, for each member and each machine, whether a dry run has been confirmed, and must turn dry run on by default until that member has confirmed one there.
- The profile store must forget the confirmation when the machine's travel, axis directions, scales, units, file mode or template change.
- The G-code post must apply all posting checks to a dry run, including the Z travel from the zero point up to the raised safe height, and must refuse a dry run that does not fit, with both values.
- The app window must ask before a first job is posted with dry run off, with Keep dry run as the default answer, and must not let Enter or Escape choose to cut.

**Rationale.** Today a first file goes straight to cutting (UF-34, SRC-20#p27). The first runs at the space are made in air with a member present (SRC-29#p9). The spindle is off as in the air-cut test (SRC-16#p27). "First job" is **assumed** to last until the member confirms a dry run, because saving a file does not show that it was run. The 10 mm is taken from the air-cut test.

**Verification.** GoogleTest checks heights and commands with the separate interpreter. Qt Test checks the defaults and the keys. The manual test watches a run over a blank. The lowest point of a dry run's path is 10 mm above the blank, and no command starts the spindle.
