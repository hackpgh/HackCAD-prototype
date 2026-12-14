---
id: DLG-DRAW-01
title: New sheet
status: active
version: 0.1.0
rev: 0
maturity: draft
area: DRAW
serves: [F-DRW-1]
satisfies: [F-DRW-1.AC1, F-DRW-1.AC2]
over: [SCR-DRAW-01]
source: [SRC-15#p11, SRC-16#p17, SRC-22#p19]
hash: 2c886af4a075
pins: [definition@0.2.0]
---

E1: What to draw | parts and assemblies of the project | list with thumbnails; the selection in Model is chosen already
E2: Sheet | — | "Letter", "Tabloid", "A4", "A3" and "Landscape" or "Portrait"; set by the project type
E3: Projection | — | two pictures, "Third angle (US)" and "First angle (Europe)"
E4: Template | drawing templates of the project type | "Plain", "Shop drawing", "Woodworking plan", "Casting"
E5: Preview | the sheet as it will be made | views as grey boxes and the scale, "Scale 1:4"
E6: Create sheet | — | default button
S1: state empty: no solid body in the project → "Nothing to draw yet · Make a part in Model first"; Create sheet is disabled
S2: state too large: the part does not fit at the smallest scale → "Too big for Letter at 1:100 · Try Tabloid" and the sheet list is highlighted
I1: entry: Drawing tab ▸ "New sheet"
I2: Enter creates; Esc closes without a sheet
A1: projection pictures have text labels and are announced as "Third angle, views unfold like a glass box"
<!-- file: prose.md -->
Asks four questions, all answered beforehand from the project type, so most members press Enter.
