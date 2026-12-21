---
id: UC-PARAM-01
title: Change one value and let the model follow
status: active
version: 0.1.0
rev: 0
area: PARAM
serves: [F-PRM-1, F-PRM-2]
realizes: [F-PRM-1.UC-1, F-PRM-2.UC-1]
satisfies: [F-PRM-1.AC1, F-PRM-1.AC2, F-PRM-1.AC6, F-PRM-1.AC7, F-PRM-2.AC1, F-PRM-2.AC2, F-PRM-2.AC3]
persona: all
screens: [SCR-PARAM-01, SCR-PARAM-02, DLG-PARAM-02]
source: [SRC-15#p8 UC-02, SRC-16#p13, SRC-18#p4, SRC-18#p5, SRC-25#p3, SRC-27#p3]
maturity: draft
hash: 6fb33659d569
pins: [definition@0.5.1, design@0.10.8]
---

G1: Set the sizes a project depends on, and change them later in one place.
P1: A project is open.
T1: The member clicks Parameters on the toolbar.
S1: Click + Add, type travel and 500, then press Enter. The next empty row is ready (SCR-PARAM-01).
S2: Add rail_len with the formula travel + 100. The row shows 600.
S3: Later, change travel to 1000. Every use updates, and the status bar says how long the rebuild took.
S4: Hover travel to see where it is used; click a use to go there.
X1: S2 — the formula loops back → the field stays open and names the loop: "a → b → a".
X2: S3 — a printer or material value is clicked → it is read-only, with a link to the profile or stock where it can be changed.
X3: S4 — a parameter in use is deleted → DLG-PARAM-02 asks what replaces it.
X4: S3 — the new value breaks a feature → the value is kept, and that feature turns red in the history.
O1: The value is stored once, and every dimension, distance and count that names it has changed.
<!-- file: prose.md -->
This is SRC-15's UC-02. The same change can be made by double-clicking any purple dimension.
