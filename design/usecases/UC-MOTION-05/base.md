---
id: UC-MOTION-05
title: Check a lift against its spring
status: active
version: 0.1.0
rev: 0
maturity: draft
area: MOTION
persona: [all]
serves: [F-MOT-4]
realizes: [F-MOT-4.UC-1]
satisfies: [F-MOT-4.AC1, F-MOT-4.AC2, F-MOT-4.AC3, F-MOT-4.AC4]
screens: [DLG-MOTION-06]
source: [SRC-26#p13, SRC-26#p14]
hash: d30cff2b707c
pins: [definition@0.3.0, design@0.4.8]
---

G1: Choose lift hardware that suits the panel it carries.
P1: The moving panel has a material.
T1: The member drags Lift-top mechanism, spring assist (pair) onto the panel.
S1: The member snaps the base plates to the frame; the mounting rules are shown (DLG-MOTION-06).
S2: The member reads the weight bar, which is amber: 10.2 lb against 14 to 22 lb.
S3: The member clicks Use the light-duty mechanism, and the bar turns green.
S4: The member drags the panel up and checks the clearance.
X1: S2 — the panel has no material → "Weight unknown. Set a material for Lift panel."
X2: S3 — no model in the library suits → the bar stays as it is, and the dialog says what range to look for.
O1: The chosen mechanism is in the assembly and on the BOM.
<!-- file: prose.md -->
Follows the coffee table tutorial, steps 12 and 13.
