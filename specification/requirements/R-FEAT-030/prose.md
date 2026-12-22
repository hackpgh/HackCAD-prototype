**Requirement.** The member picks the body with the hook and the body with the catch; HackCAD places the hooks evenly along the shared edge and cuts matching catches. They can be dragged, and both sides always move together. When closed, the hook touches only its holding face; elsewhere there is the sliding gap of the printer. HackCAD chooses the hook's length so that the plastic bends by no more than 2% when it snaps (assumed for PLA, the most brittle common filament; the material's profile may say otherwise). If the body has no room for that length, the smaller overlap that would fit is named. Defaults are 2 hooks, 8 mm wide, 1.6 mm thick, with 0.8 mm overlap (assumed).

**Rationale.** Hooks that are too short break at the first use. The formula is the usual one for a straight cantilever and lets the tool give a sound length without asking for mechanics.

**Verification.** Overlap check, gap and strain.

**As built (#136).** The step is `snap_fit` (`add_snap_fit`, `edit_snap_fit`); hook width, thickness, overlap, clearance and strain are step values with the defaults above, the nozzle and slip fit come from the printer. Hooks are spread evenly along the shared edge; dragging them in the viewport is not built yet.

**In the panel.** Model > Print features adds each of the three as one Undo and fills the clearance from the printer profile with its source named (C6, C7); dragging hooks along the edge (SCR-MODEL-15 I2) is not built.
