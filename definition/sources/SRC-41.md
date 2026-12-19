---
id: SRC-41
title: "Developer notes after testing: names, polygon sides, trackpad pan, drag to orbit (2026-12-19)"
recorded: 2026-12-19
---

> requirements gap - users need to be able to name sketches and parts.  user intuition is that double click on the name in tree view would allow change, and that it would be in sketch properties with the constraints.  Change tree behavior such that double click on an item will change its name.  Click on arrow behavior remainst the same to expand/collapse
> settting sides to a polygon is not intuitive, that a user can type into the fields in the popover is non-obvious, although it is convenient and nice to have.  Possible option is to set it as a property of the shape so that it can be modified afterwards if a user entered the value incorrectly.
> for trackpads (or some scroll wheels) zoom in/out on two finger move up and down is good.  side to side should be a pan operation.  
> After testing, option+drag as rotate seems wrong, user intuition is that this would be pan and that drag on viewport would rotate it

Question asked of the developer: "dragging on empty space currently draws a selection box (#251). If a plain drag rotates, the selection box needs another gesture, for example Shift+drag. Do you want the selection box to move to Shift+drag?"

> ok we'll try and then use tester feedback for further decisions

Context: notes from testing, 2026-12-19. Four changes follow: sketches and parts get names the member chooses, renamed by a double-click on the name in the model tree or the Sketches tab and in the item's Properties (above a sketch's constraints); a polygon keeps its number of sides as a property that can be changed after drawing, and the typed fields while drawing say that they take typing; on a trackpad a sideways two-finger drag pans while an up-and-down one still zooms; in the 3D view a plain drag on empty space orbits, Option (Alt) + drag pans, and the selection box moves to Shift + drag. The Shift + drag box is provisional: it is to be revisited with tester feedback.
