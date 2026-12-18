**Requirement.** While a sketch is open, a small button at the right end of the hint bar (24 × 24 px at 100 %) hides the solid model and shows it again. With the bodies hidden only the sketch is on screen: its grid, its projected edges and its marks. Nothing else changes: the camera, the tool and the selection stay, and the model is still rebuilt after every change, so it is current when it comes back. Project and From part need the bodies to pick from, so they show them while they are on; so do Pick a new source and picking a new face for a lost face. The choice is the member's, like the mark filter: it holds for every sketch and project, starts with the bodies shown, and never goes into the project file. Outside a sketch the bodies are always shown.

**Rationale.** Editing a sketch with the model updating live is useful, but the solid can be in the way of the drawing (SRC-37). The button sits with the other sketch display switches in the hint bar; the row under the view cube holds the view controls that work everywhere (R-VIEW-015). It has no key, as in a sketch plain letters start tools (UXR-SKETCH-002).

**Verification.** A sketch on a body is opened with the bodies shown and hidden; the bodies in the view, the camera, the tool, the rebuilt model and the member's setting are read after each click and after reopening.

- TC-1 (Qt Test): The button and its words.
- TC-2 (Qt Test): Only the sketch stays.
- TC-3 (Qt Test): The model follows while hidden.
- TC-4 (Qt Test): Project shows the bodies.
- TC-5 (Qt Test): The choice is the member's.
