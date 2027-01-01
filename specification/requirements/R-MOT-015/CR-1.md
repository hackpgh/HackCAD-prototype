---
id: R-MOT-015.CR-1
target: R-MOT-015
kind: correction
version: pending
date: 2027-01-01
issue: 114
summary: "as built (#114): a colour only when the whole weight is known and sure, the range compared only for the number of mechanisms it is stated for, what was counted is listed, a typed weight, no result while parts are rebuilt, warnings for every result that is not green, and example figures marked as such"
from: 6e5447913370
to: 2b364b449d8b
---

## Clauses

@ meta.design
- [DLG-MOTION-06.E1, DLG-MOTION-06.E2, DLG-MOTION-06.E3, DLG-MOTION-06.E4, DLG-MOTION-06.S1, DLG-MOTION-06.S2, DLG-MOTION-06.S3, DLG-MOTION-06.S4, DLG-MOTION-06.A1]
+ [DLG-MOTION-06.E1, DLG-MOTION-06.E2, DLG-MOTION-06.E3, DLG-MOTION-06.E4, DLG-MOTION-06.E5, DLG-MOTION-06.E6, DLG-MOTION-06.E7, DLG-MOTION-06.S1, DLG-MOTION-06.S2, DLG-MOTION-06.S3, DLG-MOTION-06.S4, DLG-MOTION-06.S5, DLG-MOTION-06.S6, DLG-MOTION-06.I1, DLG-MOTION-06.I2, DLG-MOTION-06.A1, SCR-ASM-01.E3]
@ C1 edit
~ A-MOT-1 MUST work out the moving weight as volume x density over the moving part and everything fixed to it, without reference bodies, within [-1%.-]{+1%; where a material has a range of densities, as the lowest and the highest weight.+}
@ C9 insert after C2
+ A-MOT-1 MUST give a result and a colour only when all of the lifted weight is known, no bought part among it is only shown as a reference, every weight that it may have gives the same result, each mechanism is held by the frame, and nothing that is lifted rests on something else.
@ C10 insert after C9
+ A-MOT-1 MUST compare the weight with the range only when as many mechanisms lift the part as the range is stated for or a whole multiple of that, and MUST otherwise say, without a colour, how many are used and for how many the range is stated.
@ C11 insert after C10
+ A-MOT-1 MUST say which parts were counted with their weight and material, which references were left out, that the weight is calculated, and that what will stand on the part is not counted.
@ C12 insert after C11
+ A-MOT-1 MUST show no colour and no weight while the parts are being rebuilt, after a rebuild that failed, and until the weight of the last rebuild is worked out.
@ C4 edit
~ A-MOT-1 MUST suggest, when the result is not green, the library mechanism of the same kind whose range includes the weight and has its middle nearest to it, or say which range to look for when there is [-none.-]{+none; a mechanism whose figures are made up as an example MUST be called one.+}
@ C6 edit
~ A-MOT-1 MUST warn in the Joints list [-when-]{+for+} [-a-]{+every+} mechanism in use [-stops-]{+whose+} [-being-]{+result+} [-green-]{+is not green, also+} after the dialog was closed.
@ C8 edit
~ A-MOT-1 MUST replace the mechanism by the suggestion with one click, keeping its joints where the mounting pattern is the same, and otherwise {+leaving the new one in the old place without joints and +}asking [-for-]{+to+} [-its-]{+place+} [-place.-]{+and join it.+}
@ C13 insert after C8
+ A-MOT-1 MUST take a weight that the member typed for a part in place of the calculated one, until the shape of that part changes.
@ V1 edit
~ 10.2 lb on a 14 to 22 lb mechanism shows amber and suggests the light-duty [-model.-]{+mechanism.+}

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -8,3 +8,3 @@
 
-**Given** a panel of 10.2 lb, a mechanism for 14 to 22 lb, and a light-duty one in the library for 8 to 14 lb.
+**Given** a panel of 10.2 lb on two mechanisms whose range, stated for a pair, is 14 to 22 lb, and a light-duty one in the library for 8 to 14 lb.
 
--- a/TC-3.md
+++ b/TC-3.md
@@ -3,3 +3,3 @@
 title: What counts
-verifies: [C1, C7]
+verifies: [C1, C7, C11]
 ---
@@ -12,2 +12,2 @@
 
-**Then** it is 2.995 kg within 1%, and then "weight unknown: Handle".
+**Then** it is 2.995 kg within 1%, the panel and the handle are listed as counted and the reference as left out, and then "weight unknown: Handle".
--- a/TC-4.md
+++ b/TC-4.md
@@ -3,3 +3,3 @@
 title: Live, and replaced
-verifies: [C5, C6, C8]
+verifies: [C5, C6, C8, C12]
 ---
@@ -12,2 +12,2 @@
 
-**Then** the result turns green without reopening, returns to amber, and the light-duty mechanism takes the place with its joints kept.
+**Then** the panel shows no result until the weight is worked out again, the result turns green without reopening, returns to amber, and the light-duty mechanism takes the place with its joints kept.
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,13 @@
+---
+id: TC-6
+title: Not sure, no colour
+verifies: [C9, C10]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** a panel of 15 lb on two mechanisms whose range, stated for a pair, is 14 to 22 lb.
+
+**When** one mechanism is taken away; or a vase is put on the panel without a joint; or the panel also hangs on the frame by a hinge; or nothing holds the mechanism; or a bought part on it is only shown as a reference; or its material is MDF, whose lightest and heaviest weights give different results.
+
+**Then** there is no colour each time, and the text says why and what to do.
--- /dev/null
+++ b/TC-7.md
@@ -0,0 +1,13 @@
+---
+id: TC-7
+title: A typed weight
+verifies: [C13]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** a panel with a typed weight of 15 lb on a mechanism for 14 to 22 lb.
+
+**When** the panel is made shorter.
+
+**Then** the result is no longer green, and the text says that the panel has changed since it was weighed.
--- a/prose.md
+++ b/prose.md
@@ -2,12 +2,15 @@
 
-- The motion engine must work out the moving weight as volume x density over the moving part and everything fixed to it, without reference bodies, within 1%.
+- The motion engine must work out the moving weight as volume x density over the moving part and everything fixed to it, without reference bodies, within 1%. Where a material has a range of densities, it keeps the lowest and the highest weight. A weight that the member typed for a part counts instead, until the shape of that part changes.
 - The motion engine must show green when the weight is within the range including its ends, amber when it is below the range but at least half of its lower end, and red when it is above the range or less than half of its lower end.
+- The motion engine must give a colour only when it is sure: all of the lifted weight is known, no bought part among it is only shown as a reference, every weight that it may have gives the same result, each mechanism is held by the frame, and nothing that is lifted rests on something else.
+- The motion engine must compare the weight with the range only when as many mechanisms are used as the range is stated for, or a whole multiple of that. Otherwise it says how many are used and for how many the range is stated.
 - The motion engine must state the effect: below the range, "would rise a little on its own"; far below, "would spring up by itself"; above, "may fall when you let go".
-- The motion engine must suggest, when the result is not green, the library mechanism of the same kind whose range includes the weight and has its middle nearest to it, or say which range to look for when there is none.
-- The motion engine must update the result within 200 ms of a rebuild while the dialog is open, and must warn in the Joints list when a mechanism in use stops being green after the dialog was closed.
+- The motion engine must say which parts were counted and which references were left out, that the weight is calculated, and that what will stand on the part is not counted.
+- The motion engine must suggest, when the result is not green, the library mechanism of the same kind whose range includes the weight and has its middle nearest to it, or say which range to look for when there is none. A mechanism with made-up figures is called an example.
+- The motion engine must update the result within 200 ms of a rebuild while the dialog is open, must show no colour and no weight until then, and must warn in the Joints list for every mechanism in use whose result is not green, also after the dialog was closed.
 - The motion engine must report "weight unknown", without a colour, when any moving part has no material or no density, and name that part.
-- The motion engine must replace the mechanism by the suggestion with one click, keeping its joints where the mounting pattern is the same, and otherwise asking for its place.
+- The motion engine must replace the mechanism by the suggestion with one click, keeping its joints where the mounting pattern is the same, and otherwise leaving the new one in the old place without joints and asking to place and join it.
 
-**Rationale.** UF-47 asks for the live check, and SRC-26#p13 gives the numbers and wording. **Assumed:** the limits of amber and red; a panel that is too heavy is red because it can fall on someone. A weight worked out without one part's material would look right and be wrong.
+**Rationale.** UF-47 asks for the live check, and SRC-26#p13 gives the numbers and wording. **Assumed:** the limits of amber and red; a panel that is too heavy is red because it can fall on someone. A weight worked out without one part's material would look right and be wrong, and so would a range for a pair that is used for one. No maker's sheet with a weight range could be confirmed on 2027-01-01, so the two mechanisms of the library, 14 to 22 lb and 8 to 14 lb for a pair, have the figures of SRC-26 and are marked as examples in the library, in the panel and here; a member needs the range of their own maker. The densities are averages from the sources that the implementation page names; a single board can differ. A mechanism is one rigid part: that the panel follows its arms is not part of this check.
 
-**Verification.** GoogleTest with weights at and around each limit; Qt Test for the wording. 10.2 lb on a 14 to 22 lb mechanism shows amber and suggests the light-duty model.
+**Verification.** GoogleTest with weights at and around each limit, and with parts that are unknown, loose or only references; Qt Test for the wording. 10.2 lb on a 14 to 22 lb mechanism shows amber and suggests the light-duty mechanism.
```
