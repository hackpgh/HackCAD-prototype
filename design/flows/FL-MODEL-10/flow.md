---
id: FL-MODEL-10
title: Put lettering, artwork or a scale on a part
status: active
version: 0.17.4
rev: 1
maturity: draft
area: MODEL
serves: [F-FEAT-11]
realizes: [UC-MODEL-11]
hash: f034d607b692
pins: [definition@0.12.4]
refs: [SCR-MODEL-14]
---

N1: start "The member clicks Text or Engrave, or drops an SVG or DXF file on a face" [SCR-MODEL-14] → N2
N2: action "The member types the text, or the width of the artwork (SCR-MODEL-14)" [SCR-MODEL-14] → N3
N3: decision "the artwork has an open outline?" → N9 "yes" | N4 "no"
N4: decision "the text does not fit on the face?" → N10 "yes" | N5 "no"
N5: action "The member picks Emboss or Engrave and the height or depth" → N6
N6: action "For a scale, the member picks 'Scale' or 'Fence scale' and clicks the zero…" → N7
N7: action "The member presses Enter" → N8
N8: end "The face carries the shape as one step, and the text and size stay editable"
N9: end "the panel counts the open outlines, with 'Show' and 'Close gaps under 0.01 mm'"
N10: end "amber outline and 'Runs over the edge of the face.'; Enter still works"
