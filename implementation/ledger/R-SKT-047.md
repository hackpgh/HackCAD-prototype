---
requirement: R-SKT-047
title: A selected sketch is drawn in place in the 3D view
status: implemented
version: 0.12.2
date: 2026-12-18
issue: 229
---

# R-SKT-047 — A selected sketch is drawn in place in the 3D view

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.12.2 | 2026-12-18 | implemented | #229 | SketchInPlace, a ViewLayer below BottomView, draws each selected sketch while none is open: plane rectangle 15 % beyond its shapes (plane colour 12 %, 1 px edge), curves 2 px accent with regions at 15 %, X/Y/normal arrows 40 units at the origin, the hidden parts dashed at 50 % over everything, and a label under the lowest corner (face words from the core view sketch.face_words). The model tree and the Sketches tab share the one selection, Shift+click toggles; Viewport keeps sketch items through a rebuild. At most two sketches at a time (24 layers). Test viewport_sketch_place_test (TC-1 to TC-5, also at 200 %). | [3D view](../narrative/architecture/viewport.md), [Adding a feature](../narrative/architecture/adding-a-feature.md) |
