---
id: R-WOOD-011.CR-1
target: R-WOOD-011
kind: correction
version: pending
date: 2026-12-27
issue: "#78"
summary: "as built (#78): the test fit runs after each change of a project with joints and tells what a new joint leaves open; gaps up to 2 in; panels of a cabinet are refused; the build order leaves out references and screws of joints; the tool is called Test fit"
from: 525d7e50e28f
to: 93f5cec1156c
---

## Clauses

@ C1 edit
~ A-WOOD-1 MUST report as a gap any distance above 0.010 in between faces that a joint brings together, beyond the joint's own fit [-gap.-]{+gap, up to 2 in; faces further apart do not count as brought together.+}
@ C2 edit
~ A-WOOD-1 MUST report as an overlap any two bodies that share a volume more than 0.001 in [-deep.-]{+deep, reference and bought bodies included.+}
@ C4 edit
~ A-WOOD-1 MUST run after each [-joint-]{+change+} [-is-]{+of+} [-made-]{+a+} [-or-]{+project+} [-changed,-]{+that has joints,+} and on request, in the background; for 50 parts it MUST finish within 2 s.
@ C5 edit
~ A-WOOD-1 MUST repair a gap or overlap in a joint on request by changing the length of the part that enters the joint, as one undoable step, and refuse when that part's length is set by a parameter, naming [-it.-]{+it, or when the part is a panel of a cabinet, whose sizes the cabinet sets.+}
@ C6 edit
~ A-UI-1 MUST outline gaps in amber and overlaps in red with hatching, and zoom to a place when it is [-clicked.-]{+clicked; the outlines MUST disappear while the parts are apart.+}
@ C8 insert after C7
+ A-UI-1 MUST tell, after a joint is made or changed, the largest place that it left open, with its repair, without the tool being open.

## Files

```diff
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,11 @@
+---
+id: TC-5
+title: Told without asking
+verifies: [C8]
+---
+
+Qt Test.
+
+**Given** the bookshelf with all joints fitting and no tool open,
+**when** a shelf gets 1/16 in shorter,
+**then** the properties say that the joint does not fit, with the gap, its size and "Fix fit"; after Fix fit the message is gone.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,4 @@
 **Requirement.** Test fit compares the parts as they stand. A space of more than 0.010 in where a joint should touch is a gap (a fit gap set on purpose does not count). Two bodies that share more than 0.001 in are an overlap. The list gives the two parts and the size, largest first, for example "Gap 1/16 in · Shelf 2 in Left side". Gaps are outlined in amber, overlaps in red and hatched; a click shows the place. It runs by itself after each joint, without holding up the window, and takes at most 2 seconds for 50 parts. Fix fit changes the length of the part that goes into the joint. If that length is set by a parameter, HackCAD names the parameter and leaves the choice to the member. When nothing is found, it says "All joints fit".
+
+**As built (#78).** The test runs after every change of a project that has joints, because a part can lose its fit without its joint being touched. What a new or changed joint leaves open is also told beside the view, with "Fix fit", while other tools are open. Faces more than 2 in apart count as parts that are no longer joined, and that is told by the joint itself. The length is changed where it was given: in the extrusion, in a dimension of the drawing, or by moving the end face when the drawing has no such size. The panel of a cabinet takes its size from the cabinet, so the repair says to change it there. A bought screw that was put in without a hole counts as an overlap.
 
```
