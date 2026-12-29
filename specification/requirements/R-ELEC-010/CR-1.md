---
id: R-ELEC-010.CR-1
target: R-ELEC-010
kind: correction
version: pending
date: 2026-12-28
issue: 116
summary: "as built (#116): two more design errors, traces stay when their part moves, a pin of no net is asked for"
from: e54efc28cc53
to: ff1c50309711
---

## Clauses

@ C4 edit
~ A-ELEC-1 MUST list as design errors: copper of different nets closer than the clearance, a trace under the smallest width, a drill hole closer than 1 mm to the outline or 0.5 mm to another hole, a part or pad beyond the outline, parts whose outlines overlap on the same side, [-and -]copper in a keep-out [-area.-]{+area, a hole without copper that goes through a trace, via or pad, and a surface pad on a side that has no copper.+}
@ C9 insert after C8
+ A-ELEC-1 MUST leave traces where they are when a part is moved, turned or put on the other side, and show the airwires of the connections that are no longer made.
@ C10 insert after C9
+ A-UI-1 MUST ask before a trace joins a pin that is on no net.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -3,3 +3,3 @@
 title: Traces and connections
-verifies: [C1, C2, C3]
+verifies: [C1, C2, C3, C9]
 ---
@@ -10 +10,2 @@
 When the trace is deleted, then one airwire for D9 is back.
+When a part with a trace on its pad is moved by 5 mm, then the trace has the same points and the airwire of the connection is shown.
--- a/TC-2.md
+++ b/TC-2.md
@@ -8,3 +8,3 @@
 Given rules 0.6 / 0.4 mm, when two parallel 0.6 mm traces of nets A0 and D2 have centres 0.9 mm apart, then there is one clearance error with nets A0 and D2, measured 0.30 and required 0.40.
-And each of these gives exactly one error of its kind: a 0.3 mm trace, a 1 mm hole whose edge is 0.8 mm from the outline, two holes 0.4 mm apart, a pad beyond the outline, two overlapping parts on the top, a trace in a keep-out area.
+And each of these gives exactly one error of its kind: a 0.3 mm trace, a 1 mm hole whose edge is 0.8 mm from the outline, two holes 0.4 mm apart, a pad beyond the outline, two overlapping parts on the top, a trace in a keep-out area, a mounting hole through a trace, a surface pad on the top of a board with copper on the bottom only.
 And two overlapping parts on opposite sides give none.
--- a/TC-3.md
+++ b/TC-3.md
@@ -3,3 +3,3 @@
 title: Check and edit on screen
-verifies: [C7, C8]
+verifies: [C7, C8, C10]
 ---
@@ -9 +9,2 @@
 When the trace segment is dragged 1 mm away and the check is run again, then it reads "0 errors · 2 unrouted"; one undo brings the error back.
+Given a pin on no net, when a trace of net SIG is ended on it, then the window says so and offers "Connect and finish"; nothing is drawn or joined until that is clicked.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,4 @@
-**Requirement.** A member draws a trace from pad to pad with bends between. A trace belongs to one net and one copper side, and keeps the width of the rules. Hand-drawn traces are locked, which means that automatic tools never move them; any trace can be locked or unlocked. Segments can be dragged, bends added, and a net deleted or re-routed. Each of these is one undo step.
+**Requirement.** A member draws a trace from pad to pad with bends between. A trace belongs to one net and one copper side, and keeps the width of the rules. Hand-drawn traces are locked, which means that automatic tools never move them; any trace can be locked or unlocked. Segments can be dragged, bends added, and a net deleted or re-routed. Each of these is one undo step. A trace to a pin that is on no net asks first whether to connect it.
+
+Moving a part leaves its traces where they are, and the connections that are now open show as airwires again. Traces that stretch with the part, and jumpers, come with route assist (R-ELEC-012, R-ELEC-018).
 
@@ -10,3 +12,5 @@
 - a part or pad beyond the outline, or two parts overlapping on one side;
-- copper in a keep-out area.
+- copper in a keep-out area;
+- a hole without copper through a trace, via or pad;
+- a surface pad on a side that has no copper.
 
```
