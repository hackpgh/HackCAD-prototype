---
title: "History and reusing sketches"
---
# History and reusing sketches

## The History bar

The History bar along the bottom lists every step that built your model. With pictures shown, each step has a small 3/4 view of the solid right after it, with that step's change in orange. A step that failed is red with a cross; steps after it are grey because they couldn't be built.

![The History bar with step pictures, a hover preview and the split view](img/history-bar.jpg)

| Do this | What happens |
|---|---|
| Hover a step | A larger picture appears in the lower-right corner of the viewport. Your model doesn't move |
| Press V (or Split view on the preview) | The viewport splits: that step on the left, the end of history on the right. Both turn, pan and zoom together; click Cameras linked to move them separately. Click another step to change the left side. V again closes it |
| Click a step | Rolls the history back to that step |
| Double-click a step | Edits it. An amber banner says which step you are editing; Back to latest returns to the end |
| Right-click a face ▸ Edit | Lists the steps that made that face, newest first |

## Editing a sketch that already made a solid

The sketch opens with a Used by strip under the toolbar: the steps built on it, such as Extrude 1 › Fillet 2 › Shell 1. Click one to change that step without closing the sketch.

You see the finished part while you edit, not the part rolled back. At this step in the banner shows it rolled back instead.

The part rebuilds a moment after you stop dragging. The old outline stays dashed so you can compare. On a very large model the rebuild waits until you let go, and the hint bar says so.

If your change breaks a later step, its chip turns red and says why. Your sketch edit is kept; fix the step from its chip, or undo.

## Reusing a sketch

The Sketches panel (beside the model tree) lists every sketch in the project. Drag one onto a face, or select it and choose:

| Choice | What you get | Use it for |
|---|---|---|
| Add to this sketch | A copy of the lines in the sketch you have open; edit them freely | A starting point you will change |
| Use here ▸ Linked | A read-only copy that follows the original. A chain chip shows where it came from; Unlink makes it a normal copy | A hole pattern shared by several parts |
| Show as reference | Violet dashed lines labelled REF. Snap to them and constrain to them; they never become part of your sketch | Lining a board up with a case |

All three are placed like library parts: pick a face, then an anchor point, then drag, rotate in 90° steps or mirror.

![The Sketches panel and the three ways to reuse a sketch](img/reusing-sketches.jpg)

**Status block.** References don't take space on the toolbar. A small pill in the lower-right corner, such as `2 REF · 2 free`, counts them. Click it or press B to list them with show/hide, Copy into sketch and remove.

**Interface sketch.** For a join between two parts (a dovetail, a peg and socket, a lid lip), select the joint ▸ Interface sketch. Draw the shape once: one part gets it added, the other gets it cut with the Fit clearance. Change the shape and both parts follow.
