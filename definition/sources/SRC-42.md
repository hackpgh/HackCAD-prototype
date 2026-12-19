---
id: SRC-42
title: "Developer notes after testing: centre the chosen step in the view (2026-12-19)"
recorded: 2026-12-19
---

> When changing between steps, the new step's area of interest should be centered.  Currently the view after selecting a step is unpreditable.  For example, switching between steps 3 and 4 results in the objevt being positioned near edge of viewport

Context: notes from testing, 2026-12-19. An attached screenshot (kept by the developer, not in the repository) showed a woodworking part with Extrude 2 chosen in the model tree and the history bar rolled back to it, the part pushed against the top edge of the 3D view. The request as taken up: when a step becomes the chosen one (history bar, model tree, moving the rollback bar), the view brings what that step drew or changed to the middle of the 3D view with a short, smooth camera move, keeping the direction of view; it moves back only when that does not fit with a margin, never closer by itself, and does not move when it is already comfortably near the middle; the same framing can be asked for on demand; with reduced motion the move is instant.
