---
id: R-CAM-029
title: Guided setup of an unknown machine
status: active
version: 0.3.0
rev: 1
page: REQ.CAM
slot: reqs
order: 29
source: [F-CAM-6.AC1, F-CAM-6.AC4, F-CAM-6.C1, F-CAM-6.C4]
constrained_by: [A-UI-1, A-PROF-1]
design: [DLG-CAM-04.E1, DLG-CAM-04.E2, DLG-CAM-04.E3, DLG-CAM-04.E4, DLG-CAM-04.E5, DLG-CAM-04.E7, DLG-CAM-04.E10, DLG-CAM-04.E11, DLG-CAM-04.S1, DLG-CAM-04.I1, DLG-CAM-04.I2]
requires: [R-CAM-004, R-CAM-026]
hash: ca9ef4d1110d
refs: [A-PROF-1, A-UI-1]
pins: [specification@0.10.28]
---

C1: A-UI-1 MUST ask in this order for a starting template or a machine to copy, travel in X, Y and Z, units and maximum feeds, the spindle's range and who starts the spindle, the way bits are changed and Z is measured again, and probe support.
C2: A-UI-1 MUST show empty fields for values that are not known.
C3: A-UI-1 MUST NOT suggest a travel.
C4: A-UI-1 MUST NOT copy travel or an air-cut confirmation from another machine.
C5: A-PROF-1 MUST refuse a travel outside 10 to 5000 mm or a feed outside 1 to 50000 mm/min.
C6: A-PROF-1 MUST show the value in the other unit to expose a mistake between inches and mm.
C7: A-UI-1 MUST open an incomplete profile at its first missing value.
C8: A-UI-1 MUST keep what was entered when the wizard is closed.
C9: A-PROF-1 MUST save a profile to the space library only when it is Ready, with the member's name and the date.
C10: A-PROF-1 MUST let a profile that is Not ready be kept in the member's own library.
C11: A-PROF-1 MUST keep the earlier version when a shared profile is replaced.
C12: A-PROF-1 MUST show who changed what.
V1: An incomplete profile becomes Ready only after its travel, feeds, spindle and bit-change commands are supplied and the air-cut test is confirmed.
