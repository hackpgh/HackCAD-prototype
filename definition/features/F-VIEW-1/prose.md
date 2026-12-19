**Problem.** Newcomers get lost in 3D: they cannot tell which face they are on, or they cut a recess mirrored because the view was flipped.

**Change.** The model is shown in 3D and turns, slides and zooms. One action goes to front, top, right, back, bottom, left or isometric, and the view can be perspective or orthographic. Whatever is under the pointer lights up before it is clicked, so members always know what they are about to select. Looking from below is labelled "Bottom (flipped on X)", with a marker for the front and back edges. The features on the top show through as faint ghosts, so a recess lands where it should.

**Done when.** Each standard view is one action away; the highlighted thing is the thing selected; the bottom view carries its label, marker and ghosts; and orbiting a model of 500,000 triangles runs at 60 frames per second on the hardware floor.

**Free rotation and navigation without a middle button (SRC-34).** The standard views and the upright orbit suit most work, but a complex part sometimes has to be turned over like an object in the hand. A free-rotation widget lets the member tilt and turn the model to any orientation, and one action brings back an upright standard view. Scrolling zooms, as members expect from other applications; a modifier key turns scrolling into orbiting or panning, so a trackpad or a mouse without a middle button can do everything a three-button mouse can.

**View controls (SRC-35, SRC-36).** Words on the view controls were large and distracting, so they take little room; but a picture alone does not explain itself to a beginner, so each one says in plain words what it does.

**A grid on the ground (SRC-38).** Without a reference, a newcomer cannot tell whether a sketch is the size of a coin or of a table. A light grid on the ground plane, spaced in the project's units, gives that at a glance. Like the other newcomer aids it is on at first and can be turned off.

**Drag to orbit, sideways to pan (SRC-41).** Testers expected a plain drag on the view to turn it and Option + drag to move it, as in other 3D tools, and a sideways two-finger drag on a trackpad to move the view while up and down zooms. The selection box, which a plain drag drew before, moves to Shift + drag. The developer chose to try this and decide further with testers' feedback, so the box gesture is provisional.
