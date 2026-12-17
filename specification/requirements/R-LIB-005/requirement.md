---
id: R-LIB-005
title: Snap a dragged part into place and propose how it joins
status: active
version: 0.2.0
rev: 0
page: REQ.LIB
slot: reqs
order: 5
requires: [R-LIB-004]
source: [F-LIB-2.AC1, F-LIB-2.C2, F-LIB-2.C3]
constrained_by: [A-LIB-1, A-ASM-1, A-UI-1, A-REND-1, A-NAME-1, M-LIB-1, A-DOC-1]
design: [SCR-LIB-02.E4, SCR-LIB-02.E6, SCR-LIB-02.S1, SCR-LIB-02.S2, SCR-LIB-02.S5, SCR-LIB-02.I2, SCR-LIB-02.A1]
hash: 5fcb4ba16eb5
pins: [specification@0.10.15]
---

C1: A-LIB-1 MUST compare the part's connectors with the holes, axes, flat faces and connectors within 24 px of the pointer, and return the matches, best first.
C2: A-LIB-1 MUST prefer a match of more connectors, then a match of equal hole size and spacing, then the nearest.
C3: A-UI-1 MUST place the part at the best match while it is dragged, light up part and target in one colour, and answer within 50 ms.
C4: A-UI-1 MUST propose the best match as a fastened joint after the drop, take it with Enter, and show the next with Tab.
C5: A-UI-1 MUST keep the part where it was dropped, marked "free", after Esc, and remove it after a second Esc.
C6: A-DOC-1 MUST store an accepted joint by references to the connector and the faces or edges of the host, so that the part follows the host.
C7: A-UI-1 MUST let the member place the part with typed X, Y and Z and the arrow keys.
V1: A motor is dragged over a plate with and without holes.
