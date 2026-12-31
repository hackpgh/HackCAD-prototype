---
id: R-CAM-013.CR-1
target: R-CAM-013
kind: correction
version: pending
date: 2026-12-30
issue: "#93"
summary: "as built (#93): the steps also for a tolerance narrower than 0.1 mm, a drill of another size has no path until it is accepted, 0.5 mm below the blank for a hole that goes through, no way deeper than the cutting length, what a tap needs before it is used, and the note for tapping by hand on the operation only until there is a setup sheet"
from: c399a1388459
to: 1a00dc78dce8
---

## Clauses

@ C1 edit
~ A-CAM-1 MUST create these sequences: plain hole, spot and drill; tapped hole, spot, tap drill and tap; countersunk hole, drill and countersink; counterbored hole, drill and counterbore pocket; hole with a [-fit,-]{+fit or with a tolerance narrower than 0.1 mm,+} drill undersize and helical bore.
@ C7 edit
~ A-CAM-1 MUST refuse a drill whose diameter differs from the hole by more than 0.05 mm unless the member accepts [-it.-]{+it; until then the operation has no path.+}
@ C10 insert after C9
+ A-CAM-1 MUST end a hole that goes through 0.5 mm below the blank unless the member types another amount, MUST say how far the bit goes below the work, and MUST NOT take a bit deeper than its cutting length, measured from the top of the blank.
@ C11 insert after C10
+ A-CAM-1 MUST refuse to tap when no operation before it opens the hole, when the pitch of the tap is not the pitch of the thread, or when nobody published or typed a spindle speed for it.

## Files

```diff
--- a/TC-4.md
+++ b/TC-4.md
@@ -12,2 +12,2 @@
 
-**Then** spot and drill are made, and the tap step is refused with "tap these by hand" in its note and on the setup sheet.
+**Then** spot and drill are made, and the tap step is refused with "tap these by hand" in its note. The setup sheet (R-CAM-028) takes the note over when it is built.
--- a/TC-6.md
+++ b/TC-6.md
@@ -10,4 +10,4 @@
 
-**When** the operation is made.
+**When** the operation is made, and then the difference is accepted.
 
-**Then** the drill is refused with a difference of 0.35 mm, and a helical cut with the flat bit is offered.
+**Then** the drill is refused with a difference of 0.35 mm, and a helical cut with the flat bit is offered; after it is accepted the operation has a path.
--- /dev/null
+++ b/TC-7.md
@@ -0,0 +1,13 @@
+---
+id: TC-7
+title: Random holes
+verifies: [C3, C7, C9, C10]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** 72 random parts with holes and countersinks, and for each of them bits of random kinds, widths and cutting lengths, with random depths.
+
+**When** every operation is made.
+
+**Then** each has a reason why there is no path, or a path that stays within the cutting length and the depth below the blank, never moves fast through material, only goes straight down with a bit that cuts downwards, and leaves the part whole.
--- /dev/null
+++ b/TC-8.md
@@ -0,0 +1,13 @@
+---
+id: TC-8
+title: A tap needs a hole
+verifies: [C11]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** a tapped hole on a machine that can tap.
+
+**When** the tap is the only operation, and then a drilling operation is put before it.
+
+**Then** the first is refused with the reason that no hole is drilled, and the second has a path.
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-- The toolpath engine must create these sequences: plain hole, spot and drill; tapped hole, spot, tap drill and tap; countersunk hole, drill and countersink; counterbored hole, drill and counterbore pocket; hole with a fit, drill undersize and helical bore.
+- The toolpath engine must create these sequences: plain hole, spot and drill; tapped hole, spot, tap drill and tap; countersunk hole, drill and countersink; counterbored hole, drill and counterbore pocket; hole with a fit or with a tolerance narrower than 0.1 mm, drill undersize and helical bore.
 - The toolpath engine must group holes of the same type and size into one operation per step.
@@ -7,7 +7,9 @@
 - The toolpath engine must tap at a feed equal to the pitch x spindle speed, and must refuse to tap on a machine whose profile does not declare tapping support.
-- The toolpath engine must refuse a drill whose diameter differs from the hole by more than 0.05 mm unless the member accepts it, and must state the difference in size.
+- The toolpath engine must refuse a drill whose diameter differs from the hole by more than 0.05 mm unless the member accepts it, and must state the difference in size; until then the operation has no path.
 - The toolpath engine must cut a hole with a flat bit along a helix when no drill of its size is owned and the flat bit is smaller than the hole.
+- The toolpath engine must end a hole that goes through 0.5 mm below the blank unless the member types another amount, must say how far the bit goes below the work, and must not take a bit deeper than its cutting length, measured from the top of the blank.
+- The toolpath engine must refuse to tap when no operation before it opens the hole, when the pitch of the tap is not the pitch of the thread, or when nobody published or typed a spindle speed for it.
 
-**Rationale.** "You choose tools and passes; the sizes come from the model" (SRC-22#p15). Tapping with the wrong feed, or on a spindle that cannot keep time, breaks the tap in the work. **Assumed:** the peck depth, the 2 mm withdrawal, the 0.05 mm tolerance, and tapping support as a profile field that is off in both shipped profiles.
+**Rationale.** "You choose tools and passes; the sizes come from the model" (SRC-22#p15). Tapping with the wrong feed, or on a spindle that cannot keep time, breaks the tap in the work. A hole deeper than about three diameters is commonly drilled in pecks, each of no more than five diameters (Wikipedia, "Drilling", checked 2026-12-30); three is the more careful number. **Assumed:** the 2 mm withdrawal, the 0.05 mm tolerance, the spring pass, the 0.5 mm below the blank, and tapping support as a profile field that is off in both shipped profiles.
 
-**Verification.** GoogleTest with the side plate's holes and with machines that cannot tap. The side plate's hole group turns into spot, drill and Tap M5, and its bore measures within Ø22 H7.
+**Verification.** GoogleTest with the side plate's holes, with machines that cannot tap, and with random holes, bits and depths. The side plate's hole group turns into spot, drill and Tap M5, and its bore measures within Ø22 H7.
```
