---
id: UC-ASM-01
title: Insert a part and join it
status: active
version: 0.17.4
rev: 1
maturity: draft
area: ASM
persona: [all]
serves: [F-ASM-2]
realizes: [F-ASM-2.UC-1, F-ASM-2.UC-2, F-ASM-2.UC-3]
satisfies: [F-ASM-2.AC1, F-ASM-2.AC2, F-ASM-2.AC3, F-ASM-2.AC5]
screens: [SCR-ASM-01, DLG-ASM-01]
flow: FL-ASM-01
source: [SRC-15#p10, SRC-16#p14, SRC-27#p12, SRC-24#p13]
hash: d86a609e58f6
pins: [definition@0.12.4]
refs: [DLG-ASM-01, SCR-ASM-01, UC-03]
---

G1: Seat a library part, or make a part move, without entering coordinates (SRC-15's UC-03).
P1: A project with at least one part is open.
T1: The member drags a part from the Library, or clicks Make it move on a part in Model.
S1: The member drops a library part on a hole, a shaft or a flat face of a placed part (SCR-ASM-01); lighting up what matches while the part is still dragged is not built yet (#331).
S2: On the drop, the most likely way to seat it is previewed, always as a fixed joint; the member presses Enter to accept.
S3: For a moving joint, the member picks the type in the Joint panel (DLG-ASM-01), then the moving part and what it moves on.
S4: The member types the limits, such as 0 and travel, and drags the part to test it.
X1: S2 — the suggestion is wrong → Tab shows the next one; after the last, the part stays where it was dropped.
X2: S3 — the two picks cannot form this joint → the panel says what the type needs, such as "A slider joint needs a straight edge, a flat face or something round" and more.
X3: S4 — the new joint contradicts another → both joints are named, nothing moves, and Remove this joint and Change to are offered.
X4: S4 — the lower limit is above the upper one → the fields are marked and the old limits stay in use.
O1: The joint is listed under Joints with its type and limits.
