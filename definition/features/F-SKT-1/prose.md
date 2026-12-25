**Problem.** In most CAD programs a newcomer must create and position a plane before drawing anything, and the drawing is left behind when the model changes.

**Change.** Any flat face can be drawn on: one of your own body, of another body, or of a bought part such as a motor or a rail. So can the Top, Front and Right planes, which can be chosen by name when nothing is selected, even where the model hides them. The sketch's origin is at the centre of the face, the view turns to face it, and the sketch follows the face when an earlier size changes. If the face disappears, the sketch is kept and flagged, never deleted.

When a face is too small to draw on or faces away, HackCAD offers a plane through it instead. A curved face offers a tangent plane at the point you picked, or a projected sketch.

Select a finished sketch, in the model tree or the Sketches tab, and the 3D view shows where it lies: its plane around its shapes, its shapes, and which way an extrude from it would go. You can see where the next step will happen before you choose it. Clicking the sketch where it is drawn keeps it selected, as clicking any other thing in the view does. A click or a box on empty space beside it keeps it too, so that a stray click does not lose it; pick something else, press Esc or Shift+click it to let it go.

While drawing, the solid model can be hidden with one click and shown again with the next. The model still follows every change you make in the sketch, so it is up to date when it comes back.

While a sketch is open the axes stay in the view: the red X, green Y and blue Z lines of the origin where they lie in the sketch's plane, and the sketch's own two axes through its origin. Only the grey reference planes are left out, so the picture is not crowded but you can always see where zero is.

**Only the sketch can be picked (SRC-44).** While a sketch was open, a click beside its shapes could select a face of the part behind it, which means nothing there. Now the model is only a background while drawing: it can be seen, and it can be referred to with the tools made for that, but a click does not select it. The face the sketch lies on is tinted, so it is plain where one is drawing.
