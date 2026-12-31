---
id: R-CAM-022.CR-2
target: R-CAM-022
kind: revision
version: pending
date: 2026-12-31
issue: "#94"
summary: "with two-sided jobs (#94): a clamp or jaw on a registration pin or where its hole is drilled is named, a vise under a blank on pins asks for a board, and a moved pin asks for the confirmation again"
from: edb0b9049a51
to: 07882c47cf40
---

## Clauses

@ C8 insert after C3
+ A-CAM-2 MUST warn when a clamp or a jaw stands on a registration pin or where its hole is drilled, naming both, and when a vise holds a blank that is placed on registration pins.
@ C5 edit
~ A-CAM-1 MUST ask for the confirmation again when the stock, the part, the [-face or-]{+face,+} the workholding {+or a registration pin +}changes.

## Files

```diff
--- /dev/null
+++ b/TC-4.md
@@ -0,0 +1,13 @@
+---
+id: TC-4
+title: A clamp on a pin
+verifies: [C8, C5]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** a turned blank on two registration pins, with a clamp beside a pin, then on it, and then with a vise.
+
+**When** the grip of both setups is checked.
+
+**Then** the clamp beside the pin needs no confirmation, the clamp on it is named with the pin, the vise asks for a board between the jaws, and moving a pin asks again.
--- a/prose.md
+++ b/prose.md
@@ -5,3 +5,4 @@
 - The simulation must warn when the contact is less than 50% of the jaw's area, when the gripped wall is thinner than 6 mm, or when the gripped face is an as-cast surface that is not flat within 0.5 mm, naming the cause and the value.
-- The toolpath engine must require the member to confirm a grip warning for this setup before posting, and must ask for the confirmation again when the stock, the part, the face or the workholding changes.
+- The simulation must warn when a clamp or a jaw stands on a registration pin or where its hole is drilled, naming both, and when a vise holds a blank that is placed on registration pins.
+- The toolpath engine must require the member to confirm a grip warning for this setup before posting, and must ask for the confirmation again when the stock, the part, the face, the workholding or a registration pin changes.
 - The toolpath engine must ask for confirmation when no workholding has been chosen, when tape is chosen, and when a clamp or the gripped face is still missing, and must not treat missing workholding as a passed check.
@@ -10,3 +11,3 @@
 
-**As built.** A clamp is a box with its place on the blank, its two sizes and its height; a new one starts at 40 x 20 mm and 15 mm above the blank, which is a start to type over and not the size of a real clamp. Placed clamps need no confirmation, and the text says that only the member can tell whether they hold tight. The jaws are 100 x 25 mm until other sizes are typed, and count as 50 mm thick (**assumed**); a surface within 0.5 mm of a jaw counts as touching it. What the vise looks like below its jaws is not known. The contact is measured on the blank as cast or as delivered; when the setup itself cuts at the jaws, a reason says that this is not counted. The job tells whether each setup is confirmed, and posting (#96) asks it.
+**As built.** A clamp is a box with its place on the blank, its two sizes and its height; a new one starts at 40 x 20 mm and 15 mm above the blank, which is a start to type over and not the size of a real clamp. Placed clamps need no confirmation unless one stands on a registration pin, and the text says that only the member can tell whether they hold tight. The jaws are 100 x 25 mm until other sizes are typed, and count as 50 mm thick (**assumed**); a surface within 0.5 mm of a jaw counts as touching it. What the vise looks like below its jaws is not known. The contact is measured on the blank as cast or as delivered; when the setup itself cuts at the jaws, a reason says that this is not counted. The job tells whether each setup is confirmed, and posting (#96) asks it.
 
```
