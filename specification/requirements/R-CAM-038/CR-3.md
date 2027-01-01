---
id: R-CAM-038.CR-3
target: R-CAM-038
kind: revision
version: pending
date: 2027-01-01
issue: 125
summary: "After a review (#125): an update makes pins anew that the board has grown over, keeps cuts through a board of another thickness, and tells what it changed; no files with a pin hole in the board"
from: 0d89410c6f6e
to: f5f612d2f183
---

## Clauses

@ C10 insert after C9
+ A-CAM-1 MUST make the registration pins anew when the job is made again and a pin stands in or too near the board or its copper, or in the way of the outline bit.
@ C11 insert after C10
+ A-CAM-1 MUST refuse to make the job again when no good place for the pins exists, and say why.
@ C12 insert after C11
+ A-CAM-1 MUST make a typed depth that went through the board before go through it after the board changed its thickness.
@ C13 insert after C12
+ A-CAM-1 MUST tell the member what it changed by itself when the job was made again, in the job and before the files are written: new places of pins with the warning not to use pin holes that were drilled before, depths and tabs.
@ C14 insert after C13
+ A-CAM-3 MUST refuse a board's job in which the hole of a pin goes through the board or its copper.

## Files

```diff
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,13 @@
+---
+id: TC-5
+title: Pins after the board changed its size or place
+verifies: [C10, C11, C13, C14]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** a board of 70 x 50 mm with copper on both sides and its job with two registration pins.
+
+**When** the board becomes wider, narrower, higher or lower, is moved, or the job is linked to another board, and the job is made again; and when a pin is typed into the board.
+
+**Then** every pin keeps its distance to the board and to the way of the outline bit, and the job says that the pins moved and that old pin holes are not to be used; pins that are still right stay. A blank with no room for pins refuses the update with the reason. The job with the typed pin gives no file.
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,13 @@
+---
+id: TC-6
+title: Depths after the board changed its thickness
+verifies: [C12, C13]
+---
+
+**Runner.** GoogleTest (core), Qt Test (shell)
+
+**Given** the job of a board 1.6 mm thick with a typed depth of 1.6 mm for a hole size and for the outline.
+
+**When** the board becomes 2.4 mm or 0.8 mm thick and the job is made again.
+
+**Then** the holes and the outline go through the board, the outline keeps its tabs, and the panel of the job and the notes before the files name each change.
--- a/prose.md
+++ b/prose.md
@@ -8,4 +8,8 @@
 - The G-code post must write the board's job as one file per side with the bit changes inside it for a profile in the mode "one file per setup", and must refuse a board's job while its machine profile is not Ready.
+- When the job is made again, the toolpath engine must make the registration pins anew when one stands in or too near the board or its copper, or in the way of the outline bit, and must refuse with the reason when no good place for them exists. Pins that are still right stay.
+- The toolpath engine must make a typed depth that went through the board before go through it after the board changed its thickness.
+- The toolpath engine must tell the member what it changed by itself, in the job and before the files are written. When pins moved it must warn not to use pin holes that were drilled before.
+- The G-code post must refuse a board's job in which the hole of a pin goes through the board or its copper.
 
-**Rationale.** SRC-16#p26 and SRC-19#p25 describe the one action. One file per side (SRC-16#p26) replaces the file per bit of SRC-21#p14 on machines that can change bits during a job. On a machine whose profile is incomplete, the job can be planned and simulated, but not posted. No machine is marked for boards until the space marks one, so HackCAD asks. As built (#125), the mark is set in Machine setup, and a copy of a machine does not take it over. The operations are made again when the member clicks Update job; until then the job is out of date, can be simulated and looked at, and is not posted.
+**Rationale.** SRC-16#p26 and SRC-19#p25 describe the one action. One file per side (SRC-16#p26) replaces the file per bit of SRC-21#p14 on machines that can change bits during a job. On a machine whose profile is incomplete, the job can be planned and simulated, but not posted. No machine is marked for boards until the space marks one, so HackCAD asks. As built (#125), the mark is set in Machine setup, and a copy of a machine does not take it over. The operations are made again when the member clicks Update job; until then the job is out of date, can be simulated and looked at, and is not posted. Until a review (#125), an update kept a pin that the larger board had grown over, and a typed depth that no longer went through a thicker board. A pin that is typed into the part of an ordinary job stays allowed (R-CAM-017); a pin in the waste of an opening does not stand in the board.
 
```
