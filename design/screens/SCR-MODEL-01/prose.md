The Model workspace is the everyday view: tree on the left, viewport in the middle, properties on the right, history below. This item covers only what modelling adds to the common window frame.

The banner takes its own strip instead of covering the model, because the view is a native window that other controls cannot lie over. It speaks for every part of the project, not only an active one, so that no failure goes unseen.

A sketch is flat and has no body, so nothing in the view used to show where it is. Selecting one now draws it in place (E7): its plane around its shapes, its shapes, its axes, and an arrow for the side an extrude goes, so the member sees where the next step will happen before choosing it. The camera stays where it is, so the member sees the sketch in the model as they were looking at it.

The drawn sketch answers the pointer (I5, SRC-38): a click on it used to fall through to the empty space behind and deselect it, which confused the developer. It takes only its own lines, fills and label, and the rest of its plane only where no body is, so the faces of the model can still be picked around and in front of it. A click or a box on empty space no longer ends the selection either (SRC-40): the developer found losing the sketch on a stray click confusing and expected it to happen often. Only Esc, picking something else, Shift+click on it or the lists let it go.

Leaving a sketch selects it again (#256): the developer finished a sketch and found the first sketch of the list selected instead of the one just edited, so the view showed the wrong sketch in place. The sketch just left is the one the member is thinking of, so it is the one marked in both lists and drawn.

**Renaming in place (SRC-41).** A double-click on a name in the model tree or the Sketches tab renames it, as testers expected; the arrow still opens and closes a part with one click, and a sketch is opened from the lists with Enter or Edit sketch in the row's menu. The Properties panel has a Name field for the selected part, sketch or step.

As built (#269): the row menu offers only what works today. A part has Rename and Delete; Hide, Make a copy, Combine and Split are left out rather than greyed until they exist, and deleting a part asks nothing because one undo brings it back. Pressing Enter on an unchanged name just closes the field, so the history gains no empty step. The Name field of E6 belongs to R-APP-029 and is not built yet.
