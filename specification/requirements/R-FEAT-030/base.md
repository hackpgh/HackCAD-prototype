---
id: R-FEAT-030
title: Join two bodies with snap fits
status: active
version: 0.2.0
rev: 0
page: REQ.FEAT
slot: reqs
order: 30
requires: [R-FEAT-023]
source: [F-FEAT-12.AC3, F-FEAT-12.C1, F-FEAT-12.C6]
constrained_by: [A-EVAL-1, A-KERN-1, A-PRM-1, A-PROF-1, A-UI-1]
design: [SCR-MODEL-15.E1, SCR-MODEL-15.E5, SCR-MODEL-15.E6, SCR-MODEL-15.I1, SCR-MODEL-15.I2]
hash: fcad5ee1be81
pins: [specification@0.20.9]
---

C1: A-EVAL-1 MUST add the given number of cantilever hooks to one body and matching catches to the other, along the edge they share.
C2: A-EVAL-1 MUST keep the clearance, printer.slip by default, between hook and catch when closed, except on the holding face, where they touch.
C3: A-EVAL-1 MUST derive the hook's length from its thickness and overlap so that the bending strain, 1.5 × thickness × overlap ÷ length², is at most 2%, or the value of the material's profile.
C4: A-EVAL-1 MUST return an error when the length needed does not fit into the body, and name the overlap that would fit.
C5: A-EVAL-1 MUST keep hooks and catches opposite each other when the number, the width or either body changes.
V1: A box and lid are closed on the model, and gaps and strain are checked.
<!-- file: TC-1.md -->
---
id: TC-1
title: Box and lid
verifies: [C1, C2, C5]
---

GoogleTest.

**Given** a 60 × 40 mm box and its lid, printer.slip = 0.2, defaults.

**When** snap fits are added; the number becomes 4; the box becomes 80 mm long.

**Then** hooks and catches are opposite each other each time; the bodies do not overlap; apart from the holding faces the smallest gap is 0.2 mm (± 0.005).
<!-- file: TC-2.md -->
---
id: TC-2
title: Strain limit
verifies: [C3, C4]
---

GoogleTest.

**Given** thickness 1.6 mm and overlap 0.8 mm; a box only 8 mm high.

**When** the hooks are made in a 30 mm high box and in the low one.

**Then** the length is at least 9.80 mm; in the low box the step is refused, and the suggested overlap builds there.
<!-- file: prose.md -->
**Requirement.** The member picks the body with the hook and the body with the catch; HackCAD places the hooks evenly along the shared edge and cuts matching catches. They can be dragged, and both sides always move together. When closed, the hook touches only its holding face; elsewhere there is the sliding gap of the printer. HackCAD chooses the hook's length so that the plastic bends by no more than 2% when it snaps (assumed for PLA, the most brittle common filament; the material's profile may say otherwise). If the body has no room for that length, the smaller overlap that would fit is named. Defaults are 2 hooks, 8 mm wide, 1.6 mm thick, with 0.8 mm overlap (assumed).

**Rationale.** Hooks that are too short break at the first use. The formula is the usual one for a straight cantilever and lets the tool give a sound length without asking for mechanics.

**Verification.** Overlap check, gap and strain.
