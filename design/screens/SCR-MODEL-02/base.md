---
id: SCR-MODEL-02
title: History bar
status: active
version: 0.1.0
rev: 0
area: MODEL
maturity: draft
serves: [F-HIST-1, F-HIST-2 (S3 S4 S5 I7), F-HIST-3 (E2 E6 E7 S7 I2), F-HIST-4 (S6 I4)]
satisfies: [F-HIST-1.AC1, F-HIST-1.AC2, F-HIST-1.AC3, F-HIST-1.AC4, F-HIST-1.AC5, F-HIST-3.AC1, F-HIST-3.AC2, F-HIST-3.AC3, F-HIST-3.AC5, F-HIST-2.AC4]
source: [SRC-16#p5, SRC-16#p14, SRC-16#p28, SRC-18#p20, SRC-18#p21, SRC-28#p5, SRC-28#p6]
hash: 74a0c752f06e
pins: [definition@0.2.0]
---

E1: Step item | one per step of the active part, left to right in build order | shows the tool icon, the name ("Fillet 2") and the key value ("r_top = 12"); a double-click on the name in the properties panel renames it.
E2: Step picture | off-screen render of the part just after the step, about 160 × 110 px, 3/4 view from front-right-top | above the name when pictures are shown; the step's change is orange.
E3: Rollback bar | vertical handle after the last built step | drag it between steps, or use Roll to end (the arrow at its top).
E4: Suppressed item | step with Suppress on | grey, name struck through, tooltip "Suppressed · right-click to switch on".
E5: Partly free dot | blue dot at the corner of a step whose sketch still has free directions | tooltip "Sketch 1 is partly free".
E6: Hover preview | enlarged picture of the hovered step in the viewport's lower-right corner, above the status pill | has a "Split view (V)" button and the line "Click the step to roll back to it".
E7: Show pictures / Hide pictures | follows the toolbar's picture setting | expanded cards or compact chips.
E8: Dependency marks | small link icon on steps that depend on the hovered one | shown only while hovering.
E9: Context menu | on a step | Edit, Rename, Suppress / Switch on, Roll back to here, Delete.
S1: empty: the part has no steps → "No steps yet · Click a plane and press S to sketch".
S2: rolled back: the bar is not at the end → steps after the bar are faded and the hint bar says "New steps go here · Roll to end to see the finished part".
S3: failed step: red border with a warning triangle and a cross on its picture; tooltip gives the one-line reason; a "Fix" link opens DLG-MODEL-01.
S4: not built: steps after a failed one are grey with a dashed border; tooltip "Not built: waiting for Shell 1".
S5: likely match: amber exclamation circle; tooltip "Check: an edge was matched by likeness"; a "Check" link opens DLG-MODEL-01.
S6: being edited: the step has an amber frame while the banner is shown.
S7: pictures pending: the old picture stays with a small spinner until the new one is ready.
S8: too many steps to fit: the bar scrolls sideways and keeps the selected step in view.
I1: click a step → the history rolls back to it; click Roll to end → the finished part.
I2: hover a step for half a second → E6; moving away hides it; the model in the viewport does not change.
I3: double-click a step → its panel or sketch opens for editing (SCR-MODEL-04).
I4: right-click a face in the viewport ▸ Edit → a list of the steps that made the face, newest first, each with its key value ("Fillet 2 — r_top", "Extrude 1 — height", "Sketch 1"); a click opens one.
I5: drag a step → an insertion bar follows; it is red where the step cannot go, and releasing there does nothing; the hint bar names the dependency.
I6: V with a step hovered or selected → Split view (SCR-MODEL-03).
I7: Delete on a step that others use → "Fillet 2 uses Extrude 1. Delete it anyway?" with Delete, Suppress instead, Cancel.
A1: the bar is a list in the tab order after the properties panel; Left and Right move between steps, Enter edits, Space suppresses, and Ctrl/Cmd+Left or Right moves the step.
A2: each item is announced with its name, value, position and state: "Shell 1, wall 2 mm, step 4 of 7, failed".
<!-- file: prose.md -->
The History bar runs along the bottom of the window and lists every step that built the active part. With pictures shown, each step is a card with a small view of the part just after it. State is always shown by colour and a second cue: triangle and cross for failed, dashed border for not built, exclamation circle for a likely match, strike-through for suppressed.

A single click rolls back and a double-click edits, as in Fusion. Hovering only looks.
