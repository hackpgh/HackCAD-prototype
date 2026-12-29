---
id: R-ELEC-008.CR-1
target: R-ELEC-008
kind: correction
version: pending
date: 2026-12-28
issue: 116
summary: "as built (#116): the copper of a one-layer board is on the bottom, controls are placed by their shaft, the library ships 13 electronic parts with their source"
from: d491da3b7391
to: 9f7d221f7142
---

## Clauses

@ C1 edit
~ A-ELEC-1 MUST create a milled board with an outline, one or two copper layers, two silkscreen layers, one drill layer and a thickness of 1.6 mm unless another is given, {+put the copper of a board with one copper layer on the bottom, +}and refuse more than two copper layers.
@ C3 edit
~ A-ELEC-1 MUST place each part by the [-centre-]{+middle+} of its [-footprint-]{+body, or a control by the middle of its shaft or lever,+} at X and Y from the board's centre, with a rotation and the side top or bottom, exact to 0.001 mm.
@ C6 edit
~ A-ELEC-1 MUST turn a library connector to face outward and put its edge on the outline when [-it-]{+its middle+} is dropped within 3 mm of the outline.
@ C11 insert after C10
+ A-LIB-1 MUST ship electronic parts on the shelves Boards, Components, Controls and Power whose sizes come from the maker's data sheet, name that source with the date it was checked, and say which sizes are HackCAD's own.

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -3,3 +3,3 @@
 title: Placing parts
-verifies: [C3, C4, C5, C6, C8]
+verifies: [C3, C4, C5, C6, C8, C11]
 ---
@@ -10,3 +10,3 @@
 When a USB-C connector is dropped 2 mm inside the lower edge, then its edge lies on the outline and it faces down; dropped 5 mm inside, then it stays there.
-Every part on the Boards, Controls and Power shelves has at least one pad, and no two of its pins share a number.
+Every part on the Boards, Components, Controls and Power shelves has at least one pad, no two of its pins share a number, and its source names a date.
 When a trace crosses a keep-out area, then the design check lists one keep-out error.
--- a/prose.md
+++ b/prose.md
@@ -1,7 +1,7 @@
-**Requirement.** A board drawn in HackCAD has an outline, one or two copper layers, silkscreen on both sides, and a drill layer. It is 1.6 mm thick unless the member says otherwise. More than two copper layers are refused.
+**Requirement.** A board drawn in HackCAD has an outline, one or two copper layers, silkscreen on both sides, and a drill layer. It is 1.6 mm thick unless the member says otherwise. More than two copper layers are refused. A board with one copper layer has it on the bottom, so that parts with legs stand on the side without copper.
 
 - The outline is a rectangle with rounded corners (radius up to half the shorter side) or a closed sketch. Width, height and radius can be typed while dragging, with Tab between them.
-- Parts come from the library with their footprint: pads, drills, silkscreen outline, pin numbers and names. Their position is measured from the board's centre, for example X −92, Y 22, and is exact.
+- Parts come from the library with their footprint: pads, drills, silkscreen outline, pin numbers and names. Their position is measured from the board's centre to the middle of the part, for example X −92, Y 22, and is exact. For a control, such as a stick or a potentiometer, it is the middle of the shaft or lever, because that is where the opening of the case goes.
 - A part can be on the top or the bottom. On the bottom its footprint is mirrored and its surface pads are on the bottom copper. It is drawn dashed while the top is shown.
-- A connector dropped within 3 mm of the edge turns to face outward and sits on the outline.
+- A connector whose middle is dropped within 3 mm of the edge turns to face outward and sits on the outline.
 - Dashed guides appear when a part lines up with another to within 0.5 mm.
@@ -11,3 +11,5 @@
 
-**Rationale.** The limit of two layers keeps the board tool small; larger designs use KiCad (SRC-15#p61). The centre as zero point follows from the tutorial's X −92 on a 220 mm board. The 3 mm, 0.5 mm and 1.6 mm values are assumed.
+The library comes with 13 electronic parts: three controller boards, an LED, a resistor and a photoresistor, four controls, and three sockets for power. Their sizes come from the makers' data sheets, and each part names its sheet. The copper ring around a hole is HackCAD's own size where the sheet gives none. A size that no source states, such as the height of a Raspberry Pi Pico on its pins, is left out and asked for.
+
+**Rationale.** The limit of two layers keeps the board tool small; larger designs use KiCad (SRC-15#p61). The centre as zero point follows from the tutorial's X −92 on a 220 mm board. The 3 mm, 0.5 mm and 1.6 mm values are assumed. Footprint collections are not copied, because of their licences and because their sizes would come without a source.
 
```
