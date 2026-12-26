---
id: UC-LIB-02
title: Insert a part and join it
status: active
version: 0.1.0
rev: 0
area: LIB
maturity: draft
persona: all
serves: [F-LIB-1, F-LIB-2]
realizes: [F-LIB-1.UC-1, F-LIB-2.UC-1, F-LIB-2.UC-2]
satisfies: [F-LIB-1.AC1, F-LIB-1.AC2, F-LIB-2.AC1, F-LIB-2.AC2, F-LIB-2.AC3, F-LIB-2.AC5, F-LIB-2.AC6]
screens: [SCR-LIB-01, SCR-LIB-02]
flow: FL-LIB-01
source: [SRC-15#p10 UC-03, SRC-16#p14, SRC-16#p15]
hash: 5400b233d34a
pins: [definition@0.11.2, design@0.16.15]
---

G1: A real part in the right place, with its holes cut where they are needed.
P1: A project is open in the Model or Assembly tab.
T1: The member opens the Library rail or presses I (SCR-LIB-01).
S1: The member searches "NEMA 17" or opens a shelf.
S2: The member picks a size and how to insert it: Reference, Part or Footprint (SCR-LIB-02).
S3: The member drags the part onto a face; matching holes and faces light up, and with Footprint the cut shows as a ghost.
S4: The member drops it; the most likely way to join is shown.
S5: The member presses Enter; missing holes are cut and the part joins the project.
X1: S1 — nothing is found → "No match · Try Import STEP, or Reference box".
X2: S3 — nothing matches → the part lies on the face at the pointer.
X3: S4 — another way is wanted → Tab shows the next option, for example rotated by 90°.
X4: S4 — the part should not be joined → Esc keeps it where it was dropped, not joined.
X5: S5 — the host is too thin or has no material there → amber note "Two holes miss the part"; the part is still inserted.
O1: The part is in the tree with its mode chip; a footprint's cut is a step in the history of the host.
<!-- file: prose.md -->
Dropping near the target and accepting a proposal replaces typing positions.
