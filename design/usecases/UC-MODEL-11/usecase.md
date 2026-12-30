---
id: UC-MODEL-11
title: Put lettering, artwork or a scale on a part
status: active
version: 0.17.4
rev: 2
area: MODEL
maturity: draft
persona: all
serves: [F-FEAT-11]
realizes: [F-FEAT-11.UC-1, F-FEAT-11.UC-2]
satisfies: [F-FEAT-11.AC1, F-FEAT-11.AC2, F-FEAT-11.AC3, F-FEAT-11.AC4, F-FEAT-11.AC5]
screens: [SCR-MODEL-14]
flow: FL-MODEL-10
source: [SRC-20#p12, SRC-23#p12, SRC-24#p22, SRC-26#p15]
hash: 681fcc0692af
pins: [definition@0.12.4]
refs: [SCR-MODEL-14]
---

G1: Raised or sunk lettering, artwork or a ruler of exact size.
P1: The part has a face.
T1: The member clicks Text or Engrave, or drops an SVG or DXF file on a face.
S1: The member types the text, or the width of the artwork (SCR-MODEL-14).
S2: The member picks Emboss or Engrave and the height or depth.
S3: For a scale, the member picks "Scale" or "Fence scale" and clicks the zero point.
S4: The member presses Enter.
X1: S1 — the artwork has open outlines → the panel counts them, such as "14 closed outlines · 2 open", with "Show" and "Close gaps under 0.01 mm".
X2: S1 — the text does not fit on the face → amber outline and "Runs over the edge of the face."; Enter still works.
O1: The face carries the shape as one step, and the text and size stay editable.
