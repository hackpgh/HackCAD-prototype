---
id: UC-CAM-06
title: Machine a casting held in a vise
status: active
version: 0.1.0
rev: 0
maturity: draft
area: CAM
persona: [all]
serves: [F-CAM-2, F-CAM-4]
realizes: [F-CAM-2.UC-2, F-CAM-4.UC-3]
satisfies: [F-CAM-2.AC3, F-CAM-2.AC4, F-CAM-4.AC4]
screens: [DLG-CAM-01, SCR-CAM-02, SCR-CAM-03]
source: [SRC-22#p14, SRC-22#p15]
hash: 9470e2f7bb97
pins: [definition@0.3.0, design@0.4.8]
---

G1: Finish a casting on its own shape, held in soft jaws.
P1: The part has an as-cast body, and a ready machine profile exists.
T1: The member clicks Job setup with the casting selected.
S1: The member sets Stock to As-cast body and Workholding to Vise, soft jaws, and clicks the face that sits in the jaws (DLG-CAM-01).
S2: The member clicks the inner face's centre as Zero and reads the grip check.
S3: The member adds Face, then Drill on the tapped-hole group, then Bore on the bearing hole (SCR-CAM-02).
S4: The member simulates and reads the final sizes (SCR-CAM-03).
X1: S2 — the gripped face is thin or rough, or the contact is small → an amber line says which and by how much; the member picks another face or clicks I have checked the grip.
X2: S3 — no tap of that size is in the space library → the tap operation offers Add bit and cannot be posted without one.
O1: The job removes only the machining allowance and reaches the holes' thread and fit.
<!-- file: prose.md -->
Follows the cast-frame tutorial, steps 12 and 13.
