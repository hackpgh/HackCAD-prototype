---
id: R-SKT-050
title: A hovered rule stands out from the rest of the sketch
status: active
version: 0.13.0
rev: 0
page: REQ.SKT
slot: reqs
order: 50
source: [F-SKT-3.AC8, F-SKT-3.C4, F-SKT-3.C5, SRC-38]
constrained_by: [A-REND-1, A-UI-1]
requires: [R-SKT-017, R-SKT-018]
design: [SCR-SKETCH-01.S11, SCR-SKETCH-01.E5, SCR-SKETCH-02.E3, UXR-SHELL-002.C1, UXR-SHELL-002.C3]
hash: 359001eca344
pins: [specification@0.17.2]
---

C1: A-REND-1 MUST draw, while a rule is hovered (R-SKT-017 C4, R-SKT-018 C3), the curves it ties together 4 px wide in the theme's hover edge colour, over a halo 12 px wide in the same colour at 35 % opacity.
C2: A-REND-1 MUST draw each point the hovered rule ties together as a filled dot 9 px across in the hover edge colour, with a 1.5 px ring in the background colour.
C3: A-REND-1 MUST draw the other geometry, glyphs and size labels of the sketch at 35 % opacity while a rule is hovered, except the glyphs and geometry of rules in conflict.
C4: A-UI-1 MUST light the hovered rule's glyph and its row in the Constraints list together, whichever of the two is hovered.
C5: A-UI-1 MUST show the highlight of C1 to C4 within 50 ms of the pointer resting on the row or the glyph, and remove it within 50 ms of the pointer leaving, leaving the sketch drawn as before.
C6: A-REND-1 MUST give the highlighted curves of C1 a contrast of at least 3:1 against the canvas background in every theme.
V1: The layers of a sketch with a hovered rule are read for widths, colours and opacities in each theme; a greyscale screenshot shows the tied geometry apart from the rest.
