---
id: R-CAM-004
title: Machine profiles that ship with HackCAD
status: active
version: 0.2.0
rev: 0
page: REQ.CAM
slot: reqs
order: 4
source: [F-CAM-5.AC4, F-CAM-5.C5, F-CAM-6.C1]
constrained_by: [A-PROF-1, A-CAM-3]
design: [DLG-CAM-01.E1, DLG-CAM-01.S3, DLG-CAM-03.E1]
requires: [R-CAM-001]
hash: ddb6e538722b
---

C1: A-PROF-1 MUST hold, for each machine, its travel in X, Y and Z, the maximum feed in X/Y and in Z, the lowest and highest spindle speed, who starts the spindle (the G-code or the member by hand), the output units, the file mode, the way Z is measured again after a bit change, bitsetter, probe and tapping support, axis directions and scales, a dialect template, and where each value came from (measured, published or not set).
C2: A-PROF-1 MUST report a profile as Ready only when all travels, feeds and spindle speeds are finite and greater than zero, the lowest spindle speed is not above the highest, the template is valid, and no air-cut confirmation is outstanding.
C3: A-PROF-1 MUST report a profile whose file mode is one file per setup as Not ready while its template's bit-change block is empty.
C4: A-PROF-1 MUST work out readiness from the stored values every time it is asked.
C5: A-PROF-1 MUST ignore any readiness flag found in a file.
C6: A-PROF-1 MUST ship "Shapeoko 3 XL" with travel 812 x 406 x 76 mm marked "published", one file per setup with a pause for each bit, Z touched off by hand at the pause, a spindle switched by hand, and no probe.
C7: A-PROF-1 MUST ship "Genmitsu (HackPGH)" with one file per setup, bit changes during the job, bitsetter yes and probe yes, and with its travel, feeds, spindle range and bit-change block not set.
C8: A-PROF-1 MUST list by name every value that keeps a profile from being Ready.
V1: On a fresh installation the Shapeoko is Ready, and the Genmitsu is Not ready with its travel and its bit-change commands both named.
