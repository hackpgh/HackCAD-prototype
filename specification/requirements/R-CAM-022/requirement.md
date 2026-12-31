---
id: R-CAM-022
title: Workholding and grip check
status: active
version: pending
rev: 2
page: REQ.CAM
slot: reqs
order: 22
source: [F-CAM-4.AC4, F-CAM-4.C5]
constrained_by: [A-CAM-2, A-CAM-1, A-KERN-1]
design: [DLG-CAM-01.E6, DLG-CAM-01.E7]
requires: [R-CAM-002, R-CAM-020]
hash: 07882c47cf40
pins: [specification@0.21.4]
refs: [A-CAM-1, A-CAM-2]
---

C1: A-CAM-1 MUST let the member choose spoilboard and clamps, a vise with soft jaws, or tape, and place clamps or pick the gripped face.
C2: A-CAM-2 MUST work out the contact area between the jaws and the stock body itself, not its bounding box.
C3: A-CAM-2 MUST warn when the contact is less than 50% of the jaw's area, when the gripped wall is thinner than 6 mm, or when the gripped face is an as-cast surface that is not flat within 0.5 mm, naming the cause and the value.
C8: A-CAM-2 MUST warn when a clamp or a jaw stands on a registration pin or where its hole is drilled, naming both, and when a vise holds a blank that is placed on registration pins.
C4: A-CAM-1 MUST require the member to confirm a grip warning for this setup before posting.
C5: A-CAM-1 MUST ask for the confirmation again when the stock, the part, the face, the workholding or a registration pin changes.
C6: A-CAM-1 MUST ask for confirmation when no workholding has been chosen, when tape is chosen, and when a clamp or the gripped face is still missing.
C7: A-CAM-1 MUST NOT treat missing workholding as a passed check.
V1: The side plate in soft jaws on its rib side passes, and a thin flange does not.
