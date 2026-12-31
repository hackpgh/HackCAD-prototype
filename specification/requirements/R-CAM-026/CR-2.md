---
id: R-CAM-026.CR-2
target: R-CAM-026
kind: correction
version: pending
date: 2026-12-31
issue: "#96"
summary: "as built (#96): the whole job is posted from the moves that were simulated, further reasons to refuse, two kinds of controller with only commands they know, a tap only with a reversing spindle, and what is not confirmed about a stop"
from: d39edfc2fe85
to: f57b4cc6491c
---

## Clauses

@ C14 insert after C13
+ A-PROF-1 MUST keep a template in the mode "one file per setup" invalid when its bit-change block holds neither a program stop (M0) nor a tool change (M6) that the profile lists as known.
@ C15 insert after C14
+ A-CAM-3 MUST refuse a job with a tapping operation unless the profile allows tapping, the G-code switches the spindle, and the template has a block that turns the spindle backwards.
@ C16 insert after C15
+ A-UI-1 MUST say, where Z is touched off by hand at a stop, that not every sending program allows that, and what to do when it does not.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -8,3 +8,3 @@
 
-**Given** a job with three bits, and a test template whose bit-change block is "(TEST CHANGE T{tool number})", with bitsetter and started by the controller.
+**Given** a job with three bits, and a test template whose bit-change block is "M0 (TEST CHANGE T{tool_number})", with bitsetter and started by the controller.
 
--- a/prose.md
+++ b/prose.md
@@ -11,2 +11,5 @@
 - The G-code post must write no bit change into a one-file-per-bit file, and must state in its summary which bit to fit and that Z must be touched off before it runs.
+- The profile store must keep a template in the mode "one file per setup" invalid when its bit-change block holds neither a program stop (M0) nor a tool change (M6) that the profile lists as known.
+- The G-code post must refuse a job with a tapping operation unless the profile allows tapping, the G-code switches the spindle, and the template has a block that turns the spindle backwards.
+- The app window must say, where Z is touched off by hand at a stop, that not every sending program allows that, and what to do when it does not.
 
@@ -14,2 +17,4 @@
 
+**As built.** Whether Z can be touched off at a program stop is **not confirmed** for the Shapeoko. Grbl by itself accepts no jogging while a program is held at M0 (source of version 1.1, checked 2026-12-31), so it depends on what the sending program does, and no page of Carbide 3D was found that says it. The dialog, the setup sheet and the manual test therefore tell the member to try it in the dry run; if it does not work, the profile has to say one file per bit. The block for a probe is checked but never written: a machine that measures with a probe is treated as one where Z is touched off by hand. The Shapeoko's spindle cannot turn backwards by itself, so a job with a thread is refused there.
+
 **Verification.** GoogleTest uses a made-up test template for machines with a bitsetter, because no shipped machine has one. It covers the order of the steps, empty and incomplete blocks and both file modes. One change is also tried by hand on the Shapeoko. In every file with more than one bit, an independent reader finds each change made at the safe height, with the spindle stopped, and the spindle running again before the bit goes down.
```
