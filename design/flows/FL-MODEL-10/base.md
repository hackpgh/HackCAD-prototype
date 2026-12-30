---
id: FL-MODEL-10
title: Put lettering, artwork or a scale on a part
status: active
version: 0.16.7
rev: 0
maturity: draft
area: MODEL
serves: [F-FEAT-11]
realizes: [UC-MODEL-11]
hash: 098ee4477d1e
pins: [definition@0.11.1]
---

N1: start "The member clicks Text or Engrave, or drops an SVG or DXF file on a face" [SCR-MODEL-14] → N2
N2: action "The member types the text, or the width of the artwork (SCR-MODEL-14)" [SCR-MODEL-14] → N3
N3: decision "the artwork has an open outline?" → N9 "yes" | N4 "no"
N4: decision "the text does not fit on the face?" → N10 "yes" | N5 "no"
N5: action "The member picks Emboss or Engrave and the height or depth" → N6
N6: action "For a scale, the member picks 'Scale' or 'Fence scale' and clicks the zero…" → N7
N7: action "The member presses Enter" → N8
N8: end "The face carries the shape as one step, and the text and size stay editable"
N9: end "'2 outlines are open' with 'Show' and 'Close gaps under 0.01 mm'"
N10: end "amber outline and 'Text runs over the edge'; Enter still works"
<!-- file: prose.md -->

<!-- no newline -->
