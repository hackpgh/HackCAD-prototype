---
id: F-FEAT-11
title: "Decoration: import, emboss, engrave, scales"
status: active
version: 0.2.0
rev: 0
page: FEAT.FEAT
slot: features
order: 11
requires: [F-FEAT-1, F-FEAT-2, F-XCH-4]
source: [SRC-15#p13, SRC-15#p20, SRC-15#p25, SRC-18#p19, SRC-18#p25, SRC-20#p12, SRC-23#p12, SRC-24#p22, SRC-26#p15]
hash: 82abd8213ee5
pins: [definition@0.12.1]
---

G1: A member puts artwork, lettering and scales on a part as real geometry.
C1: An SVG or DXF drawing can be placed on a face at a chosen size (Must, MX-4).
C2: Text or artwork can be raised from a face or sunk into it, also on a curved face (Must, MX-4).
C3: A measuring scale with ticks and numbers can be engraved from a zero point (Must, MX-4).
C4: A fence scale for a router table is ready-made: rules from front to back at both fence ends, with zero at the bit (Should, UF-31).
AC1: The word TOAST raised 0.6 mm on the toaster's front stands 0.6 mm proud, and can have its own colour (UC-1) (SRC-24#p22, step 21).
AC2: Labels engraved 0.01 in into an acrylic panel are sunk 0.01 in (UC-1) (SRC-23#p12, step 11).
AC3: A compass-rose drawing dropped on a panel 6 in across is 6 in across and centred (UC-1) (SRC-26#p15, step 14).
AC4: The fence scale has two rules 7 1/2 in long with a tick every 1/4 in and a number every inch, 0.02 in deep, zero at the centre of the bit opening, readable from the front (UC-2) (SRC-20#p12, step 10).
AC5: A drawing with an open outline is placed, and the member is told which outline is open before it is raised or sunk (UC-1).
N1: Placing text inside a sketch is F-SKT-9. Inlays are F-WOOD-6. Colour per face is F-PRT-2.
<!-- file: prose.md -->
**Problem.** Lettering, logos and rulers are what make a part look finished, and the hardest to draw by hand. Members draw them in Illustrator and then cannot get them onto the part at the right size.

**Change.** SVG and DXF drawings drop onto a face at a typed size. Text and artwork can be raised or sunk, on flat and curved faces, and stay editable. Measuring scales are generated with ticks and numbers from a zero point. A fence scale for router tables has the right direction and zero by default.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Put text or artwork on a part
---

**Actor:** a member labelling or decorating a part.

**Precondition:** a solid face, and text or a drawing file.

**Goal:** raised or sunk lettering or artwork of an exact size.

**Outcome:** the face carries the shape at the typed height or depth, and the text can still be changed.
<!-- file: usecases/UC-2.md -->
---
id: UC-2
title: Engrave a scale
---

**Actor:** a woodworker making a router table.

**Precondition:** a top with a bit opening.

**Goal:** rules that read the distance from bit to fence directly.

**Outcome:** the scales are engraved with zero at the bit.
