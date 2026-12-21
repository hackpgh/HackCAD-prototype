---
id: UC-CAM-02
title: Carve a relief
status: active
version: 0.1.0
rev: 0
maturity: draft
area: CAM
persona: [all]
serves: [F-CAM-7]
realizes: [F-CAM-7.UC-1, F-CAM-7.UC-2]
satisfies: [F-CAM-7.AC1, F-CAM-7.AC2, F-CAM-7.AC3, F-CAM-7.AC4]
screens: [SCR-CAM-01, DLG-CAM-05, SCR-CAM-02, SCR-CAM-03]
source: [SRC-15#p10, SRC-16#p25]
hash: b45db69bc867
pins: [definition@0.3.2, design@0.4.8]
---

G1: Carve a grayscale picture or a sculpted model (SRC-15's UC-17).
P1: A job exists, and the member has an image, a model or an imported mesh.
T1: The member clicks Relief in the CAM toolbar.
S1: In the Relief dialog (DLG-CAM-05) the member picks an image, or From a model.
S2: The member sets width, maximum depth, base, which shade is high and smoothing while the preview follows.
S3: The member clicks Create relief; a relief body appears, with a Relief rough and a Relief finish operation.
S4: The member reads the recommended finishing bit and the marked places that it cannot reach (SCR-CAM-02).
S5: The calculation runs in the background with its progress shown; the member simulates when it ends (SCR-CAM-03).
X1: S1 — the file is not an image that can be read → the dialog names the formats it accepts, and nothing is created.
X2: S4 — detail is finer than the bit → Use a smaller bit offers the next smaller tapered ball the space owns.
X3: S5 — the member cancels → the operations stay, marked as not calculated.
O1: A relief body and two operations are stored; the carved result has been seen at the bit's true resolution.
<!-- file: prose.md -->
The preview shows what the bit can really cut, so lost detail is seen before hours of machine time.
