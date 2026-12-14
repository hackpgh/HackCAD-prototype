**Requirement.** Select a face or a plane and press S or click Sketch. The camera turns to look straight at it within 400 ms (an assumed time), with the sketch's X axis to the right. If the computer is set to reduce motion it jumps there at once. A grid in the project's units appears, and the sketch tools replace the model tools. With nothing selected, the hint bar asks for a face or a plane.

Finish sketch stands at the right end of the toolbar, apart from the tools. Enter does the same when no tool or field is in use. Esc first stops the tool and then clears the selection; only when neither is active does it finish the sketch. The camera goes back to where it was. A sketch left with nothing in it is removed.

Letter keys have their sketch meaning only while a sketch is open: C is Circle here and Chamfer outside.

**Rationale.** Pressing Esc twice too often must not end a sketch by surprise, so it goes one step at a time, in the order of SRC-16's rules. Removing empty sketches keeps the history free of accidents.

**Verification.** A scripted session enters, draws and leaves by each route, and the toolbar, camera and document state are read after each.

- TC-1 (Qt Test): In and out.
- TC-2 (Qt Test): The camera faces the plane.
- TC-3 (Qt Test): Esc goes one step at a time.
- TC-4 (Qt Test): Enter belongs to the field first.
- TC-5 (Qt Test): Nothing drawn, nothing kept.
- TC-6 (Qt Test): Shared keys.
