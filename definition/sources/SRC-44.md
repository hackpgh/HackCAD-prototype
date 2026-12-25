---
id: SRC-44
title: "Developer note after testing: picking in a sketch, turning a polygon, library part shapes in a sketch (2026-12-25)"
recorded: 2026-12-25
---

> When in sketch mode, part faces should no longer be selectable.  currently if a sketch is created on a face for an existing part as a sketch plane, click on a face will select that and have undefined behavior.  in sketch mode, the sketch plane face should be highlighted in some way (that does not conflict with the sketch presentation) and other geometry made nonselectable until sketch is finished except for use as reference.  For polygons, their orientation can be set on initial placement but there is no apparent way to change rotation later.
>
> For the parts library, it should be possible to import the part's sketch as a reference.  For example, say a part needs to have a hole matching the outer geometry of a hex nut.  Since we already have a hex nut in the library, user should be able to select it and add to sketch as a copy with constraints already applied internally when it is a composite shape.  orientation would matter here, so if possible a side profile should be available so that both horizontal and vertical orientations can be used.  Reasoning is that for many of the parts a user would otherwise have to keep a reference of the part dimensions in order to add them to sketches for cutouts, particularly in the case of nuts electric components for 3d print projects.  As the parts exist, they can be used as the refernce source so that a user doesn't have to keep redundant records of their dimensions.

Context: a note from testing, 2026-12-25. Taken up as three parts. First: while a sketch is open only the sketch can be picked, the tools that take reference geometry from the model excepted, and the face the sketch lies on is tinted. Second: a polygon has an angle that can be changed after it is drawn. Third: the shape of a library part, seen from the top, the front or a side, can be brought into an open sketch, as a copy that is ready with its rules and sizes or as a reference.
