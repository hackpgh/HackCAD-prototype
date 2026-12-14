---
id: TC-1
title: The acrylic panel
verifies: [C1, C2, C3, C4]
---

GoogleTest, core (SRC-23#p17, step 16).

**Given** a panel with an outline, five holes and three engraved labels.
**When** it is exported with "HackPGH laser" without any change; with "Plain"; and with a space profile that names the cut layer `C00`.
**Then** the first is one DXF with 6 closed contours on CUT in red and all label outlines on ENGRAVE in black; the second has the same layers in black; and the third uses `C00`.
