---
id: SCR-MODEL-02
title: History bar
status: active
version: 0.15.4
rev: 8
area: MODEL
maturity: draft
serves: [F-HIST-1, F-HIST-2 (S3 S4 S5 I7), F-HIST-3 (E2 E6 E7 S7 I2), F-HIST-4 (S6 I4), F-VIEW-1 (I1)]
satisfies: [F-HIST-1.AC1, F-HIST-1.AC2, F-HIST-1.AC3, F-HIST-1.AC4, F-HIST-1.AC5, F-HIST-3.AC1, F-HIST-3.AC2, F-HIST-3.AC3, F-HIST-3.AC5, F-HIST-2.AC4, F-VIEW-1.AC17]
source: [SRC-42, SRC-16#p5, SRC-16#p14, SRC-16#p28, SRC-18#p20, SRC-18#p21, SRC-28#p5, SRC-28#p6]
hash: 23ec41cd5749
pins: [definition@0.11.2, design@0.16.15]
refs: [DLG-MODEL-01, SCR-MODEL-03, SCR-MODEL-04, SCR-PARAM-04, SCR-SHELL-06]
---

E1: Step item | one per step of the active part, left to right in build order | shows the tool icon, the name ("Fillet 2") and the key value ("r_top = 12"); Rename in its menu (E9) puts a field over the name, where Enter keeps the new name, and Esc or a click elsewhere keeps the old one.
E2: Step picture | off-screen render of the part just after the step, drawn at 160 × 110 px and shown at 128 × 88 px, 3/4 view from front-right-top | above the name when pictures are shown; the step's change is orange. A sketch step shows its drawing as a selected sketch shows in the model (its plane's light rectangle, its regions lightly filled, its shapes in the accent colour) over the part before it; an empty sketch shows its plane as large as the origin planes, and while the part has no body yet the picture fits the sketches. The hover card of E6 draws sketch steps the same way.
E3: Rollback bar | vertical handle after the last built step | a narrow handle, 4 × 22 px; drag it between steps; Roll to end is a small arrow button (⇥) just after it, shown only while the history is rolled back.
E4: Suppressed item | step with Suppress on | grey, name struck through, tooltip "Suppressed · right-click to switch on".
E5: Partly free dot | blue dot at the corner of a step whose sketch still has free directions | tooltip "Sketch 1 is partly free".
E6: Hover preview | enlarged picture of the hovered step in the viewport's lower-right corner, above the status pill | shows the step's place ("Step 2 of 7 · Sketch 1") and key value, a "Split view (V)" button and the line "Click the step to roll back to it".
E7: "Show step pictures" / "Hide step pictures" | small flat button at the right end of the bar; a setting of the member, on in guided mode until it is chosen; hidden in a window lower than 640 px at 100 %, where the steps show name and value only, without changing the setting | expanded cards or compact chips.
E8: Dependency marks | small link icon on steps that depend on the hovered one | shown only while hovering.
E9: Context menu | on a step | Edit, Rename, Suppress / Switch on, Only when (SCR-PARAM-04), Roll back to here, Delete.
S1: empty: the part has no steps → "No steps yet · Click a plane and press S to sketch".
S2: rolled back: the bar is not at the end → steps after the bar are faded and the hint bar says "New steps go here · Roll to end to see the finished part".
S3: failed step: red border with a warning triangle and a cross on its picture; tooltip gives the one-line reason; a "Fix" link opens DLG-MODEL-01.
S4: not built: steps after a failed one are grey with a dashed border; tooltip "Not built: waiting for Shell 1".
S5: likely match: amber exclamation circle; tooltip "Check: an edge was matched by likeness"; a "Check" link opens DLG-MODEL-01.
S6: being edited: the step has an amber frame while the banner is shown.
S7: pictures pending: the old picture stays with a small spinner until the new one is ready.
S8: too many steps to fit: the bar scrolls sideways and keeps the selected step in view.
I1: click a step → the history rolls back to it, and the 3D view brings what the step drew or changed to its middle (SCR-SHELL-06.I17); click Roll to end → the finished part, brought into view the same way.
I2: hover a step for half a second → E6; moving away hides it; the model in the viewport does not change.
I3: double-click a step → its panel or sketch opens for editing (SCR-MODEL-04); a step no tool's panel can show (an extrude of a box without a sketch, a pattern of steps, a mirror no longer linked, an idler end) is selected and shown.
I4: right-click a face in the viewport ▸ Edit → a list of the steps that made the face, newest first, each with its key value ("Fillet 2 — r_top", "Extrude 1 — height", "Sketch 1"); a click opens one.
I5: drag a step → an insertion bar follows; it is red where the step cannot go, and releasing there does nothing; the hint bar names the dependency.
I6: V with a step hovered or selected → Split view (SCR-MODEL-03).
I7: Delete on a step that others use → "Fillet 2 uses Extrude 1. Delete it anyway?" with Delete, Suppress instead, Cancel.
A1: the bar is a list in the tab order after the properties panel; Left and Right move between steps and choose the step reached, as a click does (I1), Enter edits, Space suppresses, and Ctrl/Cmd+Left or Right moves the step.
A2: each item is announced with its name, value, position and state: "Shell 1, wall 2 mm, step 4 of 7, failed".
