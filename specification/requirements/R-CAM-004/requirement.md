---
id: R-CAM-004
title: Machine profiles that ship with HackCAD
status: active
version: pending
rev: 4
page: REQ.CAM
slot: reqs
order: 4
source: [F-CAM-5.AC4, F-CAM-5.C5, F-CAM-6.C1]
constrained_by: [A-PROF-1, A-CAM-3]
design: [DLG-CAM-01.E1, DLG-CAM-01.S3, DLG-CAM-03.E1]
requires: [R-CAM-001]
hash: 462cf16549fe
refs: [A-PROF-1]
pins: [specification@0.21.3]
---

C1: A-PROF-1 MUST hold, for each machine, its travel in X, Y and Z, the maximum feed in X/Y and in Z, the lowest and highest spindle speed, who starts the spindle (the G-code or the member by hand), the output units, the file mode, the way Z is measured again after a bit change, bitsetter, probe and tapping support, axis directions and scales, a dialect template, and where each value came from (measured, published or not set).
C2: A-PROF-1 MUST report a profile as Ready only when all travels, feeds and spindle speeds are finite and greater than zero, the lowest spindle speed is not above the highest, the units, the file mode and who starts the spindle are known, the template is valid, and no air-cut confirmation is outstanding.
C3: A-PROF-1 MUST report a profile whose file mode is one file per setup as Not ready while its template's bit-change block is empty.
C4: A-PROF-1 MUST work out readiness from the stored values every time it is asked.
C5: A-PROF-1 MUST ignore any readiness flag found in a file.
C6: A-PROF-1 MUST ship "Shapeoko 3 XL" with travel 812 x 406 x 76 mm marked "published", one file per setup with a pause for each bit, Z touched off by hand at the pause, a spindle switched by hand, and no probe.
C8: A-PROF-1 MUST list by name every value that keeps a profile from being Ready.
V1: On a fresh installation the Shapeoko is Ready; a profile without travel and bit-change commands is Not ready, with both named.
