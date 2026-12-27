---
id: R-WOOD-011.CR-2
target: R-WOOD-011
kind: clarification
version: 0.21.3
date: 2026-12-27
issue: "#371"
summary: "specification audit (#371): woodworking, fabrication, stock and architecture items as built; test cases backfilled; criteria linked to their clauses"
from: 93f5cec1156c
to: 641c716907b1
---

## Clauses

@ C1 edit
~ A-WOOD-1 MUST report as a gap any distance above 0.010 in between faces that a joint brings together, beyond the joint's own fit [-gap,-]{+gap;+} [-up-]{+for a joint that cannot be made it MUST take the distance between the faces where they are at most 2 in apart and otherwise the shortest distance between the two parts, which it does not offer+} to [-2 in; faces further apart do not count as brought together.-]{+repair.+}
@ C2 edit
~ A-WOOD-1 MUST report as an overlap any two bodies that share a volume more than 0.001 in deep, reference and bought bodies [-included.-]{+included, except the screws of a joint in the parts that it joins and a part in the hole that its footprint cuts.+}
@ C4 edit
~ A-WOOD-1 MUST run after each change of a project that has joints, [-and on request, -]in the [-background;-]{+background, and+} for 50 parts [-it MUST -]finish within 2 [-s.-]{+s; in a project without a joint it MUST run no test, overlapping parts included, and A-UI-1 says to join two parts.+}
@ C5 edit
~ A-WOOD-1 MUST repair a gap or overlap in a joint on request by changing the length of the part that enters the joint, as one undoable step, and refuse {+with the reason +}when that[- part's-] length is set by a parameter, naming it, [-or -]when the part is a panel {+or drawer part +}of a cabinet, [-whose-]{+when+} [-sizes-]{+it is bought or a reference, when no length closes+} the [-cabinet-]{+joint,+} [-sets.-]{+and for a place that only moving or another size mends.+}
@ C8 edit
~ A-UI-1 MUST tell, after a [-joint-]{+change+} [-is-]{+that+} [-made-]{+brings a gap+} or [-changed,-]{+overlap that was not there before,+} the largest [-place-]{+new+} [-that it left open,-]{+one+} with its [-repair,-]{+repair and outline all new ones,+} without the tool being [-open.-]{+open; what a project has when it is opened is not told.+}

## Files

```diff
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,11 @@
+---
+id: TC-6
+title: Without joints, and what is meant to be inside
+verifies: [C1, C2, C4]
+---
+
+GoogleTest and Qt Test. Automated: shell test `viewport_test_fit_test.says_what_it_needs_without_joints`; core tests `test_fit.a_hundredth_of_an_inch_is_the_limit`, `two_boards_without_a_joint_overlap`, `a_reference_in_a_part_is_an_overlap`, `no_kind_of_joint_reports_itself` and `a_cabinet_as_designed_fits`. The footprint exception and the distance of parts more than 2 in apart are not tested.
+
+**Given** parts without a joint; a tenon joint moved 0.009 in and 0.012 in; and every kind of joint and a cabinet with drawers as they are made,
+**when** they are tested,
+**then** without a joint the tool reads "Join two parts to test the fit" and lists nothing; 0.009 in is no gap and 0.012 in is one; and no joint reports itself or its screws.
--- a/prose.md
+++ b/prose.md
@@ -1,4 +1,6 @@
-**Requirement.** Test fit compares the parts as they stand. A space of more than 0.010 in where a joint should touch is a gap (a fit gap set on purpose does not count). Two bodies that share more than 0.001 in are an overlap. The list gives the two parts and the size, largest first, for example "Gap 1/16 in · Shelf 2 in Left side". Gaps are outlined in amber, overlaps in red and hatched; a click shows the place. It runs by itself after each joint, without holding up the window, and takes at most 2 seconds for 50 parts. Fix fit changes the length of the part that goes into the joint. If that length is set by a parameter, HackCAD names the parameter and leaves the choice to the member. When nothing is found, it says "All joints fit".
+**Requirement.** Test fit compares the parts as they stand. A space of more than 0.010 in where a joint should touch is a gap (a fit gap set on purpose does not count). Two bodies that share more than 0.001 in are an overlap. The list gives the two parts and the size, largest first, for example "Gap 1/16 in · Shelf 2 in Left side". Gaps are outlined in amber, overlaps in red and hatched; a click shows the place. It runs by itself after each change of a project with joints, without holding up the window, and takes at most 2 seconds for 50 parts. Fix fit changes the length of the part that goes into the joint. If that length is set by a parameter, HackCAD names the parameter and leaves the choice to the member. When nothing is found, it says "All joints fit".
 
 **As built (#78).** The test runs after every change of a project that has joints, because a part can lose its fit without its joint being touched. What a new or changed joint leaves open is also told beside the view, with "Fix fit", while other tools are open. Faces more than 2 in apart count as parts that are no longer joined, and that is told by the joint itself. The length is changed where it was given: in the extrusion, in a dimension of the drawing, or by moving the end face when the drawing has no such size. The panel of a cabinet takes its size from the cabinet, so the repair says to change it there. A bought screw that was put in without a hole counts as an overlap.
+
+A project without any joint is not tested, even where parts overlap: the tool says to join two parts. Bought bodies count like any other; only the screws of a joint, and a part in the hole its footprint cuts, are meant to be inside another part.
 
```
