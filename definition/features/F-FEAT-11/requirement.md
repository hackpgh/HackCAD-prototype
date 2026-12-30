---
id: F-FEAT-11
title: "Decoration: import, emboss, engrave, scales"
status: active
version: 0.12.4
rev: 1
page: FEAT.FEAT
slot: features
order: 11
requires: [F-FEAT-1, F-FEAT-2, F-XCH-4, F-SKT-9]
source: [SRC-15#p13, SRC-15#p20, SRC-15#p25, SRC-18#p19, SRC-18#p25, SRC-20#p12, SRC-23#p12, SRC-24#p22, SRC-26#p15]
hash: 3f5652b05157
pins: [definition@0.12.1]
refs: [F-PRT-2, F-SKT-9, F-WOOD-6, UC-1, UC-2]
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
