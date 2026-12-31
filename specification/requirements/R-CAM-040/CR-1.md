---
id: R-CAM-040.CR-1
target: R-CAM-040
kind: revision
version: pending
date: 2026-12-30
issue: 423
summary: "as built (#423): a depth counts from the top of the blank, shown and typed, and is kept from the top of the part"
from: 33193904f155
to: 7fc0a431c271
---

## Clauses

@ meta.status
- draft
+ active
@ meta.source
- ~
+ [F-CAM-2.C1]
@ meta.constrained_by
- ~
+ [A-CAM-1]
@ meta.design
- ~
+ [SCR-CAM-02.E2, SCR-CAM-02.S1]
@ meta.requires
- ~
+ [R-CAM-002, R-CAM-003, R-CAM-010]
@ C1 replace
- TODO — one obligation per clause, RFC 2119 keyword.
+ A-CAM-1 MUST count the depth of a cut that is shown, typed, listed or named in a message from the top of the blank as it lies on the machine in its setup.
@ C2 insert after C1
+ A-UI-1 MUST name this place in words beside the depth, with how much lower the part begins and how deep the cut is in the part when the two differ.
@ C3 insert after C2
+ A-CAM-1 MUST leave the operation and its path as they are when the depth that is shown is typed, in the units and the rounding of the display.
@ C4 insert after C3
+ A-CAM-1 MUST keep a typed depth in the project as the distance below the top of the part, so that a project made before and a blank that is changed keep how deep the cut goes into the part.
@ C5 insert after C4
+ A-CAM-1 MUST refuse a depth that cannot be cut, with a reason that counts from the top of the blank.
@ V1 replace
- TODO — what fails if C1 is violated.
+ No number that is typed as it is shown cuts deeper or less deep than before.

## Files

```diff
--- /dev/null
+++ b/TC-1.md
@@ -0,0 +1,13 @@
+---
+id: TC-1
+title: The same number was another cut
+verifies: [C1]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** a plate with a hole 6 mm deep, in a blank that is 2 mm thicker above it, and a pocket for the hole.
+
+**When** the depth of 8 mm that the panel shows is typed, and then 5 mm.
+
+**Then** the panel and the list both say 8 mm, and typing it changes nothing, where the same number put into the project as before gives a path 10 mm deep; 5 mm is cut 5 mm below the top of the blank.
--- /dev/null
+++ b/TC-2.md
@@ -0,0 +1,13 @@
+---
+id: TC-2
+title: Any shown number, typed again
+verifies: [C1, C3]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** random parts in random blanks, upright and turned over, with the zero on top or at the underside, every kind of cut from the top, with and without a depth typed before, in millimetres, decimal and fractional inches.
+
+**When** the depth is typed as the display rounds it, and then another depth.
+
+**Then** the first leaves the operation's path as it was; the list has the same number as the panel, for a V-carve at most that number; the other depth is cut as deep as it says, or refused.
--- /dev/null
+++ b/TC-3.md
@@ -0,0 +1,13 @@
+---
+id: TC-3
+title: A project made before
+verifies: [C4]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** operations with a depth of 4 mm that an older version saved, in blanks that are 0, 2 and 4.5 mm thicker above the part, and a pocket with a typed depth.
+
+**When** the paths are made, and the blank of the pocket gets 5 mm thicker.
+
+**Then** every cut goes 4 mm into the part and shows 4, 6 and 8.5 mm; the pocket stays as deep in the part, and its shown depth grows by 5 mm.
--- /dev/null
+++ b/TC-4.md
@@ -0,0 +1,13 @@
+---
+id: TC-4
+title: Depths that cannot be
+verifies: [C5]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** a pocket, a bored hole and a countersink in blanks that are thicker than the part.
+
+**When** a depth is typed that ends above the part, above the hole, below the hole's floor, or is not the depth of the screw head.
+
+**Then** each is refused with a reason that counts from the top of the blank, and the depth of the screw head typed as shown is accepted.
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,13 @@
+---
+id: TC-5
+title: Facing
+verifies: [C1]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** a part in a blank that is 3 mm thicker above it, and a facing.
+
+**When** 2 mm is typed.
+
+**Then** the facing shows 3 mm before; then it takes off 2 mm and leaves 1 mm above the part.
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,13 @@
+---
+id: TC-6
+title: The panel names the place
+verifies: [C1, C2, C3]
+---
+
+**Runner.** Qt Test (shell)
+
+**Given** a board in a blank that is 1/4 in thicker above it, and a pocket.
+
+**When** the operation is opened, the shown depth is typed, and then another one.
+
+**Then** the line below the depth names the top of the blank, how much lower the part begins and how deep the cut is in the part; the first changes nothing, and the list has the second number.
--- a/prose.md
+++ b/prose.md
@@ -1,5 +1,10 @@
-**Requirement.** TODO
+**Requirement.** A depth has one starting place, the top of the blank as it lies on the machine in that setup. It is the same for the number in the panel, the number that a member types, the list of paths and the messages.
 
-**Rationale.** TODO
+- The panel must name the place below the number, and say how deep the cut is in the part when the blank is thicker than the part.
+- Typing the number that is shown must change nothing, in millimetres and in inches, although the display rounds.
+- The project must keep the depth below the top of the part. A project made before keeps every cut as deep as it was, and a pocket stays as deep in the part when its blank gets thicker.
+- A depth that does not reach the part, goes deeper than the hole, or differs from what a screw head or the width of a line asks for must be refused with the reason.
 
-**Verification.** TODO
+**Rationale.** The top of the blank can be measured before anything is cut, with a caliper or the touch plate, and most setups have their zero there. The top of the part lies inside the wood until the blank is faced. A facing is as deep as what it takes off, which would be 0 or less from the top of the part. In a setup from below, the side that lies up is the top. How deep a bit reaches counts from the blank as well. The part stays the reference for what is kept, because a pocket belongs to the part and not to the board that was bought.
+
+**Verification.** GoogleTest with random parts, blanks, setups, kinds of cut and units, which types each shown number back; Qt Test for the panel.
```
