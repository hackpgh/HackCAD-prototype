---
id: TC-3
title: No plane, bodies shown and hidden, 200 %
verifies: [C4, C5]
---

Framework: Qt Test.

**Given** a sketch open on the Front plane in a project whose ground grid is on, at 100 % and at 200 % interface scale.

**When** the bodies are hidden with the switch of R-SKT-048, and shown again, and Project is started.

**Then** the lines of C1 to C3 are in the view in every case at 1.5 px (3 px at 200 %), and no layer is an origin plane, a selected sketch's rectangle or the ground grid.
