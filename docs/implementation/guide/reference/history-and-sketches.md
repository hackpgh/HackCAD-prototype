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
| Double-click a step | Edits it. An amber banner says which step you are editing; Back to latest returns to the end. You can type at once: the first field is ready. From another tab, such as CAM or Assembly, HackCAD goes to Model first |
| Right-click a face ▸ Edit | Lists the steps that made that face, newest first |

## Editing a sketch that already made a solid

The sketch opens with a Used by strip under the toolbar: the steps built on it, such as Extrude 1 › Fillet 2 › Shell 1. Click one to change that step without closing the sketch.

You see the finished part while you edit, not the part rolled back. At this step in the banner shows it rolled back instead.

The part rebuilds a moment after you stop dragging. The old outline stays dashed so you can compare. On a very large model the rebuild waits until you let go, and the hint bar says so.

If your change breaks a later step, its chip turns red and says why. Your sketch edit is kept; fix the step from its chip, or undo.

## Reusing a sketch

The Sketches panel (beside the model tree) lists every sketch in the project as a card with a picture, its name, its part and how often it is used. The filters above the list show the sketches of one part, with one tag, or only the used or unused ones; Tags… in a sketch's right-click menu gives it tags. Select a card and choose:

| Choice | What you get | Use it for |
|---|---|---|
| Use here ▸ Copy | A new sketch on the face you pick, with the same lines, rules and sizes, which you then change on their own; it remembers which sketch it came from | The same holes in another part, changed a little |
| Add to this sketch | A copy of the lines in the sketch you have open; edit them freely | A starting point you will change |
| Use here ▸ Linked | A read-only copy that follows the original. A chain chip shows where it came from; Unlink makes it a normal copy | A hole pattern shared by several parts |
| Show as reference | Violet dashed lines labelled REF. Snap to them and constrain to them; they never become part of your sketch | Lining a board up with a case |

To place a copy, press Use here ▸ Copy below the list and click a face. The copy follows the pointer by its anchor and snaps to the face's edges, corners and middle. Choose the anchor in the hint bar (or press A), turn it by 90° with Rotate 90° or R, mirror it with Mirror or M, and click or press Enter to place it; Esc ends without a copy, and one undo takes a placed copy back.

With a sketch open, the buttons below the list are Add to this sketch and Show as reference. You can also drag a card onto the canvas: HackCAD then asks which of the two you mean. Hover a choice to see it in place; Esc or a click elsewhere adds nothing. The sketch comes in where it lies in the project, not where you dropped it. Right-click a line of a reference, or press ⋯ in the References section of the right panel, to copy it into the sketch, move, turn, mirror, hide or remove it.

Linked is not built yet; its button is grey.

![The Sketches panel and the three ways to reuse a sketch](img/reusing-sketches.jpg)

**Status block.** References don't take space on the toolbar. While a sketch is open, a small pill in the lower-right corner of the view, such as `2 REF`, counts them. Click it or press B to list them, each with an eye to hide or show it, Copy into sketch and Remove. A hidden reference still counts. The list closes when you move the pointer away or choose another tool; a project opens with it as you last left it with a click or B. It also says when [parts in front are see-through](assembly-and-output.md#seeing-what-is-inside). Free parts are not counted yet.

**Interface sketch.** For a join between two parts (a dovetail, a peg and socket, a lid lip), select the joint ▸ Interface sketch. Draw the shape once: one part gets it added, the other gets it cut with the Fit clearance. Change the shape and both parts follow.
