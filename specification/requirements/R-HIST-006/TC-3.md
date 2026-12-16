---
id: TC-3
title: Replace, confirm, remove
verifies: [C4, C5, C6]
---

GoogleTest `repair.a_guess_waits_for_somebody` and `repair.a_projected_edge_is_followed_again`, for sketches and projected edges. The steps below follow with the first step type that takes edges.

**Given** the plate of R-HIST-005.TC-4 (a), where the fillet has lost its edge, and the one of TC-3, where the match is likely.

**When** a face is offered as replacement; then an edge made by a later step; then the edge made by line-9; the likely match is confirmed; undo is called once for each successful command.

**Then** the first two are refused with the reasons "needs an edge" and "made by a later step". The third builds the fillet and all later steps. The confirmed reference now contains line-9 and its state is found. Each undo restores the state before its command exactly.
