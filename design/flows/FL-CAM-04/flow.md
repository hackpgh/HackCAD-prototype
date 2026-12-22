---
id: FL-CAM-04
title: Carve a relief
status: active
version: 0.16.7
rev: 0
maturity: draft
area: CAM
serves: [F-CAM-7]
realizes: [UC-CAM-02]
hash: 71c71a198718
pins: [definition@0.11.2, design@0.16.15]
---

N1: start "The member clicks Relief in the CAM toolbar" [SCR-CAM-01] → N2
N2: action "In the Relief dialog (DLG-CAM-05) the member picks an image, or From a model" [DLG-CAM-05] → N3
N3: decision "the file is not an image that can be read?" → N11 "yes" | N4 "no"
N4: action "The member sets width, maximum depth, base, which shade is high and smoothing…" → N5
N5: action "The member clicks Create relief; a relief body appears, with a Relief rough…" → N6
N6: action "The member reads the recommended finishing bit and the marked places that it…" [SCR-CAM-02] → N7
N7: decision "detail is finer than the bit?" → N12 "yes" | N8 "no"
N8: action "The calculation runs in the background with its progress shown; the member…" [SCR-CAM-03] → N9
N9: decision "the member cancels?" → N13 "yes" | N10 "no"
N10: end "A relief body and two operations are stored; the carved result has been seen…"
N11: end "the dialog names the formats it accepts, and nothing is created"
N12: end "Use a smaller bit offers the next smaller tapered ball the space owns"
N13: end "the operations stay, marked as not calculated"
