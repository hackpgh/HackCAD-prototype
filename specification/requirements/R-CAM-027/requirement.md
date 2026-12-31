---
id: R-CAM-027
title: Dry run on by default for a first job
status: active
version: pending
rev: 2
page: REQ.CAM
slot: reqs
order: 27
source: [F-CAM-5.AC3, F-CAM-5.AC7, F-CAM-5.C4]
constrained_by: [A-CAM-3, A-PROF-1]
design: [DLG-CAM-03.E4, DLG-CAM-03.E8, DLG-CAM-03.I2, DLG-CAM-03.A2, UXR-CAM-001.C1, UXR-CAM-001.V1, SCR-CAM-04.E1]
requires: [R-CAM-024]
hash: 5976af4f2c73
pins: [specification@0.21.4]
refs: [A-CAM-3, A-PROF-1, A-UI-1]
---

C1: A-CAM-3 MUST raise every Z coordinate of a dry run by one fixed amount: the deepest cut, plus the height of the highest workholding above the stock, plus 10 mm, so that the lowest point is at least 10 mm above both.
C2: A-CAM-3 MUST NOT write any spindle start in a dry run.
C3: A-CAM-3 MUST tell the member to leave the spindle off where it is switched by hand.
C4: A-CAM-3 MUST keep the bit changes, the X and Y movements and the feeds of the real job in a dry run.
C5: A-CAM-3 MUST start a dry-run file with the comment DRY RUN.
C6: A-CAM-3 MUST end a dry-run file's name with -DRYRUN.
C7: A-PROF-1 MUST keep, for each member and each machine, whether a dry run has been confirmed.
C8: A-PROF-1 MUST turn dry run on by default until that member has confirmed one there.
C9: A-PROF-1 MUST forget the confirmation when anything in the machine's profile changes that changes what a file does: travel, axis directions, scales, units, file mode, template and controller, spindle, speeds and feeds, probe, how Z is set and measured, and tapping.
C10: A-CAM-3 MUST apply all posting checks to a dry run, including the Z travel from the zero point up to the raised safe height.
C11: A-CAM-3 MUST refuse a dry run that does not fit, with both values.
C12: A-UI-1 MUST ask before a first job is posted with dry run off, with Keep dry run as the default answer.
C13: A-UI-1 MUST NOT let Enter or Escape choose to cut.
V1: The lowest point of a dry run's path is 10 mm above the blank, and no command starts the spindle.
