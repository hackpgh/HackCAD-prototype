---
id: R-CAM-014.CR-1
target: R-CAM-014
kind: correction
version: pending
date: 2026-12-30
issue: "#93"
summary: "as built (#93): the floor of the model or a typed depth ends a V-carve, an engraved line narrower than the tip is cut wider and reported while a V-carve leaves it uncut, how far a screw head stands out with a bit of another angle, and the shapes that a pointed bit cannot cut"
from: 46ca82e360d0
to: 975806a6df91
---

## Clauses

@ C1 edit
~ A-CAM-1 MUST set a countersink's depth so that its diameter at the surface matches the hole's countersink diameter within 0.05 mm, for the angle of the bit that is [-used.-]{+used, and MUST say by how much a screw head stands out when that angle is not the one of the countersink.+}
@ C3 edit
~ A-CAM-1 MUST V-carve closed shapes by varying the depth so that the bit touches both [-edges.-]{+edges, down to the floor that the model gives the shape or to a shallower depth that the member typed.+}
@ C4 edit
~ A-CAM-1 MUST NOT cut outside the shape by more than 0.02 [-mm.-]{+mm, except along an engraved line that C8 reports.+}
@ C8 edit
~ A-CAM-1 MUST report{+ engraved+} lines narrower than the bit's tip as "will be wider than drawn", with both [-widths.-]{+widths; in a V-carve it MUST leave such a place uncut and report it with its width.+}
@ C9 insert after C8
+ A-CAM-1 MUST refuse a shape that does not begin at the top of the part with upright sides or that runs out over the side of the part, and a bit whose angle nobody typed.

## Files

```diff
--- a/TC-4.md
+++ b/TC-4.md
@@ -8,3 +8,3 @@
 
-**Given** a line 0.1 mm wide and a bit with a 0.2 mm tip.
+**Given** an engraved line 0.1 mm wide and a bit with a 0.2 mm tip.
 
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,13 @@
+---
+id: TC-5
+title: Random shapes
+verifies: [C2, C3, C4, C5, C9]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** 24 random parts, each with a sunk shape of random corners and depth, and V-bits of random angles, tips, widths and cutting lengths.
+
+**When** the shape is V-carved and engraved.
+
+**Then** each operation has a reason why there is no path, or a path that is nowhere wider or deeper than the drawing, stays within the cutting length and never moves fast through material.
--- a/prose.md
+++ b/prose.md
@@ -2,10 +2,11 @@
 
-- The toolpath engine must set a countersink's depth so that its diameter at the surface matches the hole's countersink diameter within 0.05 mm, for the angle of the bit that is used.
+- The toolpath engine must set a countersink's depth so that its diameter at the surface matches the hole's countersink diameter within 0.05 mm, for the angle of the bit that is used, and must say by how much a screw head stands out when that angle is not the one of the countersink.
 - The toolpath engine must engrave a line along its centre at the depth that gives the line's width, taking the bit's angle and tip width into account.
-- The toolpath engine must V-carve closed shapes by varying the depth so that the bit touches both edges, and must not cut outside the shape by more than 0.02 mm.
+- The toolpath engine must V-carve closed shapes by varying the depth so that the bit touches both edges, down to the floor that the model gives the shape or to a shallower depth that the member typed, and must not cut outside the shape by more than 0.02 mm, except along an engraved line that is reported as wider.
 - The toolpath engine must limit every V-cut to the bit's cutting length and to the stock's thickness less 1 mm, must flatten the floor at that depth, and must report where a floor was flattened.
-- The toolpath engine must report lines narrower than the bit's tip as "will be wider than drawn", with both widths.
+- The toolpath engine must report engraved lines narrower than the bit's tip as "will be wider than drawn", with both widths; in a V-carve it must leave such a place uncut and report it with its width.
+- The toolpath engine must refuse a shape that does not begin at the top of the part with upright sides or that runs out over the side of the part, and a bit whose angle nobody typed.
 
-**Rationale.** Fine lines need a pointed bit; a flat one would leave blunt grooves (SRC-20#p20). Without a depth limit, a wide letter could be cut straight through the board.
+**Rationale.** Fine lines need a pointed bit; a flat one would leave blunt grooves (SRC-20#p20). Without a depth limit, a wide letter could be cut straight through the board. A shape that is open at the side has no second edge there, so a pointed bit would cut wider than drawn.
 
-**Verification.** GoogleTest with trigonometric reference values. A 60 degree bit engraves the fence scale's 0.02 in lines at 0.44 mm deep.
+**Verification.** GoogleTest with trigonometric reference values and with random shapes and bits. A 60 degree bit engraves the fence scale's 0.02 in lines at 0.44 mm deep.
```
