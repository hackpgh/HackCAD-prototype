---
title: "Features: History and rebuild"
def_version: 0.10.2
status: draft
updated: 2026-12-20
page_id: FEAT.HIST
---

# Features: History and rebuild

### F-HIST-1 — Editable history timeline

**Requires:** F-FEAT-1, F-APP-2

**Problem.** In most CAD tools a member who notices a mistake twenty steps later either lives with it or starts again. FreeCAD spreads the same information over a tree and several modes; direct modellers keep no history that can be edited.

**Change.** Every modelling action becomes a step in one visible, ordered history. Any step can be opened and edited, moved, or switched off, and the history can be rolled back to look at, or add to, an earlier state. Only the steps that can be affected are rebuilt, so a 50-step part rebuilds in under a second. Problems appear on the step that has them.

Conditional steps that a yes/no parameter switches on and off are a separate feature (F-PRM-4) that uses the same history.

**F-HIST-1.UC-1 — Look back through the steps and add one in the middle**

**Actor:** a member with a finished part.

**Precondition:** the part has several steps.

**Goal:** see how the part was built, and insert a step where it belongs.

**Outcome:** the member sees the part as it was after any step, adds the new step there, and the later steps are rebuilt on top of it.

**F-HIST-1.UC-2 — Reorder or switch off a step**

**Actor:** an intermediate member comparing two versions of a part.

**Precondition:** the part has at least two independent steps.

**Goal:** try the part without a step, or with two steps swapped, without losing any settings.

**Outcome:** the model shows the change at once, an impossible order is refused with its reason, and everything can be undone.

### F-HIST-2 — Edits keep downstream references; failed rebuild recovery

**Requires:** F-HIST-1

**Problem.** When an early dimension changes, the geometry kernel builds a new solid and numbers its faces and edges again. A tool that remembers "edge 12" then rounds the wrong edge or fails. This is the best-known frustration of FreeCAD, and it teaches members not to touch finished work.

**Change.** Every step remembers the faces and edges it uses by how they were made, not by a number. After an edit each reference has one of three results. It is found, and nothing needs saying. Or the best match is clear but not certain: the step is built and marked, and the member confirms or re-picks. Or it is lost: the step is not built, says what is missing, and offers the closest match to pick.

A step that fails for any other reason behaves in the same way: the problem is on the step, the last good model stays on screen, and the error coach offers a value that works, Edit, Suppress or Undo. Nothing is deleted and nothing is moved silently.

**F-HIST-2.UC-1 — Change an early dimension and keep everything downstream**

**Actor:** a member resizing a finished part.

**Precondition:** the part has steps that use faces and edges made by earlier steps.

**Goal:** change an early size without repairing the later steps.

**Outcome:** the part rebuilds with every later step on the same faces and edges as before.

**F-HIST-2.UC-2 — Repair a step whose face or edge has gone**

**Actor:** a member who changed a sketch so that an edge disappeared.

**Precondition:** a later step used that edge.

**Goal:** understand what is missing and point the step at the right edge.

**Outcome:** the step and those after it build again, or the likely match is confirmed; the repair can be undone.

**F-HIST-2.UC-3 — Recover from a step that cannot be built**

**Actor:** a novice who typed a value that is too large.

**Precondition:** a step failed.

**Goal:** get back to a working model without knowing how the kernel works.

**Outcome:** the member applies the suggested value, edits the step, suppresses it or undoes, and the later steps build again.

### F-HIST-3 — Step pictures and Split view

**Requires:** F-HIST-1, F-VIEW-1

**Problem.** A list of names such as "Fillet 2" tells a novice nothing about which step spoiled the shape. Finding it means rolling back step by step.

**Change.** Each step carries a small three-quarter view of the part as it was after that step, with the step's own change in orange. Failed steps are red with a cross, and steps that could not be built are grey. The picture can be enlarged without moving the model, and any step can be put side by side with the finished part, with both views turning together.

**F-HIST-3.UC-1 — Find the step that spoiled the shape**

**Actor:** a member who sees a wrong shape.

**Precondition:** the part has several steps.

**Goal:** find the responsible step without rolling back through them all.

**Outcome:** the member recognises the step from its picture and opens it.

**F-HIST-3.UC-2 — Compare a step with the finished part**

**Actor:** a member checking what later steps did.

**Precondition:** the part has at least two steps.

**Goal:** look at an earlier state next to the final one from the same direction.

**Outcome:** both are visible together and turn together; nothing in the history has changed.

### F-HIST-4 — Editing an earlier step

**Requires:** F-HIST-1, F-HIST-2, F-HIST-3

**Problem.** Other tools roll the model back when an old sketch is opened and hide everything after it. Members lose track of where they are, and have to hunt through the timeline for the step they want.

**Change.** An amber banner names the step being edited and offers the way back. A sketch that already made a solid shows the steps built on it, and each opens in place. A step broken by the edit turns red with its reason, and the edit is kept. Starting from a face works too: HackCAD lists the steps that made it.

**F-HIST-4.UC-1 — Edit a sketch that already made a solid**

**Actor:** a member changing an early sketch.

**Precondition:** the sketch feeds at least one later step.

**Goal:** change the sketch and, if needed, the steps built on it, without getting lost.

**Outcome:** the sketch and the steps are changed, the member saw which step was open all along, and returns to the finished part.

**F-HIST-4.UC-2 — Go from a wrong face to the step that made it**

**Actor:** a member who sees a wrong corner.

**Precondition:** a finished part.

**Goal:** open the step that made that face without knowing its name.

**Outcome:** the right step is open for editing.

### F-HIST-5 — Final result while sketching

**Requires:** F-HIST-4, F-FEAT-2

**Problem.** In Fusion, opening a sketch rolls the model back and hides the result, so members change a number, finish, look, and go back again. Members have asked for years to see the result while sketching.

**Change.** The finished part stays visible while its old sketch is edited. It is rebuilt in the background when a drag pauses and after each typed value, and the old outline stays as a dashed ghost for comparison. On heavy parts the rebuild waits until the drag ends, and the hint says so. One switch shows the part as it was at that step instead.

**F-HIST-5.UC-1 — See the finished part change while sketching**

**Actor:** a member tuning the outline of a finished part.

**Precondition:** the sketch feeds later steps.

**Goal:** judge the effect of a drag or a value on the finished part before leaving the sketch.

**Outcome:** the member sees old and new shape together, and finishes the sketch knowing the result.

## Revision history

| Version | Date | Change |
|---|---|---|
| 0.10.2 | 2026-12-20 | as built: shell, draft, split, fit, edge profile, conditions and final-result acceptance criteria made measurable (#292) |
| 0.5.1 | 2026-12-18 | definition audit: criteria brought in line with what is built (#232) |
| 0.4.4 | 2026-12-16 | built since #168 (#18 #19 #22 #24 #27 #28 #177): measurable bars for the conflict card, naming, background rebuild and dimension values; F-SKT-6 requires F-HIST-2 (#178) |
| 0.4.1 | 2026-12-15 | audit (#168): F-VIEW-1 cites SRC-35 and SRC-36, gains the icon row (C8, AC9-AC12) as built; smoothness and typical part replaced by 60 fps at 500,000 triangles; F-APP-5 AC5 gets the 1280 x 800 window; F-HIST-5 C2 and C4 get 150 ms and 1 second |
| 0.2.0 | 2026-12-14 | Page created |
| 0.5.1 | 2026-12-18 | definition audit: criteria brought in line with what is built (#232) |
| 0.4.4 | 2026-12-16 | built since #168 (#18 #19 #22 #24 #27 #28 #177): measurable bars for the conflict card, naming, background rebuild and dimension values; F-SKT-6 requires F-HIST-2 (#178) |
| 0.4.1 | 2026-12-15 | audit (#168): F-VIEW-1 cites SRC-35 and SRC-36, gains the icon row (C8, AC9-AC12) as built; smoothness and typical part replaced by 60 fps at 500,000 triangles; F-APP-5 AC5 gets the 1280 x 800 window; F-HIST-5 C2 and C4 get 150 ms and 1 second |
| 0.2.0 | 2026-12-14 | Page created |
