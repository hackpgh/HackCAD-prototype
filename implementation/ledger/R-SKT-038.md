---
requirement: R-SKT-038
title: The Sketches panel lists every sketch
status: implemented
version: 0.20.12
date: 2026-12-31
issue: 106
---

# R-SKT-038 — The Sketches panel lists every sketch

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.20.12 | 2026-12-31 | implemented | #106 | A sketch that others are linked to counts as used by them, and deleting it asks first | [The Sketches panel and copies of a sketch](../narrative/architecture/sketch-copies.md), [Linked and interface sketches](../narrative/architecture/linked-sketches.md) |
| 0.20.12 | 2026-12-21 | partial | #61 | SketchShelf in the Sketches tab: a card per sketch with a picture drawn straight on at 160 x 110 and kept by the key of its drawing (one redrawn after a change, C5), name, part and uses (steps whose settings name it, C2), filters by part, tag and Used / Not used that all must match (C3), Tags… in the row menu with tag_sketch (C4), the empty and no-match states with Clear filters (C7); TC-1 to TC-4 in sketch_shelf_test, TC-5 in model_tree_rename_test. Partial: linked instances and reference overlays (C2) are not built, so they are not counted | [The Sketches panel and copies of a sketch](../narrative/architecture/sketch-copies.md) |
| 0.18.0 | 2026-12-19 | partial | #269 | In the Sketches tab a double-click on a sketch's name renames it in place, and Enter or Edit sketch in its new right-click menu opens it (C6; TC-5 in shell.model_tree_rename_test). The list, thumbnails and empty states exist from earlier work without a ledger entry; tags (C4) and the filters (C3) are not checked here | [Window and projects](../narrative/architecture/window.md) |
