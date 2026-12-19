**Requirement.** The move of R-VIEW-017 can be asked for at any time with Shift+F or View ▸ Bring into view: for the chosen steps, else for what is selected, else for the whole model, and even when the area is already near the middle. Zoom to fit, which fills the view, takes a chosen step's area too, rather than the whole model. A checkbox on the Navigation page of Settings turns the automatic move off; it is on at first and kept for the member.

**Rationale.** F, the key the developer suggested, is Fillet in HackCAD, so the recommended key is Shift+F, beside Shift+Z for Zoom to fit; the choice of key is the developer's and can change. There is no button in the view, as controls inside the 3D view stay few and small. The automatic move is a newcomer aid, and newcomer aids are on by default. Zoom to fit had fallen back to the whole model for a step that made no body of its own, such as an extrude joined into an earlier body, because the selection names the step's ID as a body.

**Notes for the builder.** `Viewport::zoomToFit` and `pointsToFit` take the selection; a step's selection item is the body of the step's ID (`bodyOf`), which the scene lacks for a joining step, so the area comes from R-VIEW-017 instead. The setting belongs with `navigation()` in `Settings`.

**Verification.** Shift+F, the menu item and Zoom to fit are tried with a step, faces and nothing selected; the checkbox is unchecked, a step chosen, and the setting read back after a restart.

- TC-1 (Qt Test): Bring into view on demand.
- TC-2 (Qt Test): Zoom to fit frames a joining step.
- TC-3 (Qt Test): The setting turns the automatic move off.
