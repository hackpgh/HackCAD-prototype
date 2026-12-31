---
id: R-CAM-017.CR-1
target: R-CAM-017
kind: revision
version: pending
date: 2026-12-31
issue: 94
summary: "as built (#94): no cut comes within 1 mm of a pin and an outline names the margin its bit needs, typed pin places leave 3 mm of material or stand in the part with a note, one diameter for all pins and their longest length, a turn without two pins is not ready"
from: 570fae296285
to: cc47dfdcc473
---

## Clauses

@ C6 edit
~ A-CAM-1 MUST treat a failed pin check as a reason that blocks [-posting.-]{+posting; a turned setup after the first that has no two pins MUST count as failed.+}
@ C7 edit
~ A-CAM-1 MUST move the outline cut to the last setup and cut it last [-there.-]{+there when it places pins.+}
@ C8 insert after C7
+ A-CAM-1 MUST NOT give a path to a cut that comes closer than 1 mm to a pin, MUST name the pin, and for an outline MUST name the margin that the bit needs.
@ C9 insert after C8
+ A-CAM-1 MUST refuse a typed pin hole that leaves less than 3 mm to the edge of the blank or to the side of the part; it MUST take a pin that stands in the part and say that its hole stays there.
@ C10 insert after C9
+ A-CAM-1 MUST give all pins of a job one diameter, and MUST say how long a pin may be: 6 mm in the spoilboard and half the thickness of the blank.

## Files

```diff
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,13 @@
+---
+id: TC-5
+title: The bit of the outline beside a pin
+verifies: [C8]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** the router table with 1/4 in pins and a 1/4 in bit for the outline.
+
+**When** the paths are worked out, first with a margin of 1/2 in and then with one of 0.658 in and new pins.
+
+**Then** the first outline has no path and names the pin and the margin of 0.658 in, and the second outline has a path that stays 1 mm away from both pins.
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,13 @@
+---
+id: TC-6
+title: Typed places
+verifies: [C9, C10]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** the router table with its turned setup.
+
+**When** a pin is typed outside the blank, too near to its edge, too near to the part, into the part, and with another diameter than the other pin.
+
+**Then** only the pin in the part is taken, with a note that its hole stays there; every other one is refused with the reason.
--- a/prose.md
+++ b/prose.md
@@ -7,7 +7,10 @@
 - The toolpath engine must work out where each pin hole lies after the flip and report an error naming the pin and the distance when it misses its hole by more than 0.05 mm.
-- The toolpath engine must treat a failed pin check as a reason that blocks posting.
-- The toolpath engine must move the outline cut to the last setup and cut it last there.
+- The toolpath engine must treat a failed pin check as a reason that blocks posting; a turned setup after the first that has no two pins must count as failed.
+- The toolpath engine must move the outline cut to the last setup and cut it last there when it places pins.
+- The toolpath engine must not give a path to a cut that comes closer than 1 mm to a pin, must name the pin, and for an outline must name the margin that the bit needs.
+- The toolpath engine must refuse a typed pin hole that leaves less than 3 mm to the edge of the blank or to the side of the part; it must take a pin that stands in the part and say that its hole stays there.
+- The toolpath engine must give all pins of a job one diameter, and must say how long a pin may be: 6 mm in the spoilboard and half the thickness of the blank.
 
-**Rationale.** The flip axis and the pins are easy to get wrong (UF-27, SRC-20#p26), and an error ruins the second side. The 3 mm wall, the 6 mm depth in the spoilboard and the 0.05 mm tolerance are assumed.
+**Rationale.** The flip axis and the pins are easy to get wrong (UF-27, SRC-20#p26), and an error ruins the second side. The 3 mm wall, the 6 mm depth in the spoilboard, the 0.05 mm tolerance, the 1 mm between a bit and a pin and the longest pin are assumed. As built (#94), the margin of the third clause has room for the pin but not always for the bit of the outline beside it: a 1/4 in pin and a 1/4 in bit take 0.658 in, so that the router table's 1/2 in margin holds the pins and its outline gets no path until the margin is wider or the bit narrower. Two pins that lie evenly about the middle also fit when the blank is turned about the other axis; the marked front edge and the sentence of R-CAM-018 are what guards against that.
 
-**Verification.** GoogleTest works through the router table's numbers and moves a pin off the axis. The router table's pins are at (0.25, 7.5) and (20.75, 7.5) in, and land on themselves after the flip.
+**Verification.** GoogleTest works through the router table's numbers, moves a pin off the axis, and checks random blanks, parts, zeros, turns and pins with a separate calculation. The router table's pins are at (0.25, 7.5) and (20.75, 7.5) in, and land on themselves after the flip.
```
