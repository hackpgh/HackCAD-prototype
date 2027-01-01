---
id: UC-MOTION-05
title: Check a lift against its spring
status: active
version: pending
rev: 2
maturity: draft
area: MOTION
persona: [all]
serves: [F-MOT-4]
realizes: [F-MOT-4.UC-1]
satisfies: [F-MOT-4.AC1, F-MOT-4.AC2, F-MOT-4.AC3, F-MOT-4.AC4]
screens: [DLG-MOTION-06]
flow: FL-MOTION-05
source: [SRC-26#p13, SRC-26#p14]
hash: 5c1244425dd8
pins: [definition@0.12.4]
refs: [DLG-MOTION-06]
---

G1: Choose lift hardware that suits the panel it carries.
P1: The moving panel has a material.
T1: The member inserts two of Lift-top mechanism, spring assist in Assembly.
S1: The member joins each mechanism to the frame and to the panel; the mounting rules are shown (DLG-MOTION-06).
S2: The member reads the weight bar, which is amber: 10.2 lb against 14 to 22 lb.
S3: The member clicks Use Lift-top mechanism, light-duty; both are replaced, and the result is green.
S4: The member drags the panel up and checks the clearance.
X1: S2 — the panel has no material → "Weight unknown" and "Set a material for Lift panel.", without a colour; the member sets it or types the weight.
X2: S3 — no model in the library suits → the bar stays as it is, and the dialog says what range to look for.
X3: S2 — one mechanism is in use and the range is stated for a pair → "Not clear", without a colour, and the panel says that one is missing.
X4: S3 — the other model has another mounting pattern → the new ones stand in the old place without joints, and the panel says to place and join them again.
O1: The chosen mechanism is in the assembly and on the BOM.
