---
id: R-SKT-034
title: "Corner groups: one value for many corners"
status: active
version: pending
rev: 2
page: REQ.SKT
slot: reqs
order: 34
source: [F-SKT-7.C1, F-SKT-7.C2, F-SKT-7.C3, F-SKT-7.C4, F-SKT-7.AC1, F-SKT-7.AC2, F-SKT-7.AC3, F-SKT-7.AC5]
constrained_by: [A-DOC-1, A-SOLV-1]
requires: [R-SKT-012, R-SKT-017, R-PRM-006]
design: [SCR-SKETCH-03.E2, SCR-SKETCH-03.E3, SCR-SKETCH-03.E4, SCR-SKETCH-02.S4]
hash: 45304611f70f
pins: [specification@0.21.4]
refs: [A-DOC-1, A-SOLV-1]
---

C1: A-SOLV-1 MUST store a corner group as one radius dimension on one of its corners plus equal rules from that corner to each other one, where the distance of a chamfer is the radius of a construction arc about its corner point.
C2: A-SOLV-1 MUST make the corners of a group Round (a tangent arc of the radius), Chamfer (a straight cut that takes the same distance off both sides) or Sharp (no change, the same as 0).
C3: A-SOLV-1 MUST regroup the corners of a four-cornered shape for All the same, Top / bottom, Left / right, Diagonals and Each its own, and offer only All the same and Each its own for other shapes.
C4: A-SOLV-1 MUST give a group that is split off the type and the value expression of the group it came from, so that no corner moves.
C5: A-SOLV-1 MUST give a corner that joins a group that group's type and value.
C6: A-SOLV-1 MUST letter the groups A, B, C and so on, keep a group's letter while it exists, and give a new group the first unused letter.
C7: A-SOLV-1 MUST write a group in the rule list as one row, "Corners A (top) equal · R = r_corner" or "Corners B (bottom) equal · chamfer = 2", in place of the rules that hold its corners.
C8: A-SOLV-1 MUST leave the shape's other dimensions as they are when a corner changes, measured to the original corner points.
C9: A-DOC-1 MUST record each regrouping, change of type and change of value as one undo step.
C10: A-SOLV-1 MUST leave each corner its arc, or its chamfer line and construction arc, under the same IDs, and the shape its dimensions, while a size of the shape or of a group changes and the finish of the corner stays.
C11: A-DOC-1 MUST say "Its corners are larger than fits: make them smaller, or the sketch larger." in the reason of a step that no longer finds its region, when a group of that sketch has the largest size that fits in place of its own.
V1: The handheld outline of SRC-18 is built step by step, and its radii, letters and overall size are read after each step.
