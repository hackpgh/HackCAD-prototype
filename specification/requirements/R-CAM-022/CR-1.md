---
id: R-CAM-022.CR-1
target: R-CAM-022
kind: revision
version: pending
date: 2026-12-30
issue: "#95"
summary: "as built (#95): the simulation finds what could go wrong before a bit moves, plays the job in the view, estimates its run time and checks the grip; it names what it does not know"
from: 6e7c221f7d49
to: edb0b9049a51
---

## Clauses

@ C5 edit
~ A-CAM-1 MUST ask for the confirmation again when the stock, the {+part, the +}face or the workholding changes.
@ C6 edit
~ A-CAM-1 MUST ask for confirmation when no workholding has been [-chosen.-]{+chosen, when tape is chosen, and when a clamp or the gripped face is still missing.+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -5,4 +5,4 @@
 - The simulation must warn when the contact is less than 50% of the jaw's area, when the gripped wall is thinner than 6 mm, or when the gripped face is an as-cast surface that is not flat within 0.5 mm, naming the cause and the value.
-- The toolpath engine must require the member to confirm a grip warning for this setup before posting, and must ask for the confirmation again when the stock, the face or the workholding changes.
-- The toolpath engine must ask for confirmation when no workholding has been chosen, and must not treat missing workholding as a passed check.
+- The toolpath engine must require the member to confirm a grip warning for this setup before posting, and must ask for the confirmation again when the stock, the part, the face or the workholding changes.
+- The toolpath engine must ask for confirmation when no workholding has been chosen, when tape is chosen, and when a clamp or the gripped face is still missing, and must not treat missing workholding as a passed check.
 
@@ -10,2 +10,4 @@
 
+**As built.** A clamp is a box with its place on the blank, its two sizes and its height; a new one starts at 40 x 20 mm and 15 mm above the blank, which is a start to type over and not the size of a real clamp. Placed clamps need no confirmation, and the text says that only the member can tell whether they hold tight. The jaws are 100 x 25 mm until other sizes are typed, and count as 50 mm thick (**assumed**); a surface within 0.5 mm of a jaw counts as touching it. What the vise looks like below its jaws is not known. The contact is measured on the blank as cast or as delivered; when the setup itself cuts at the jaws, a reason says that this is not counted. The job tells whether each setup is confirmed, and posting (#96) asks it.
+
 **Verification.** GoogleTest with the as-cast plate and modified copies. The side plate in soft jaws on its rib side passes, and a thin flange does not.
```
