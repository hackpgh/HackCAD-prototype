---
requirement: R-SKT-047
title: A selected sketch is drawn in place in the 3D view
status: implemented
version: 0.18.0
date: 2026-12-19
issue: 268
---

# R-SKT-047 — A selected sketch is drawn in place in the 3D view

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.18.0 | 2026-12-19 | implemented | #268 | The box that keeps a selected sketch is now Shift + drag (C8); a box of nothing still keeps it, and a plain drag on empty space orbits and keeps it too | [3D view](../narrative/architecture/viewport.md) |
| 0.17.0 | 2026-12-18 | implemented | #256 | Leaving a sketch by Finish sketch, Esc or another workspace selects it (SketchMode::finish); ModelTree::showSketches sets the current card without selecting it (C13, #256). Test viewport_sketch_place_test theEditedSketchStaysSelected (TC-10). | [3D view](../narrative/architecture/viewport.md) |
| 0.15.1 | 2026-12-18 | implemented | #251 | A box drag that holds no part keeps a selected sketch (C8, #251) | [3D view](../narrative/architecture/viewport.md) |
| 0.15.0 | 2026-12-18 | implemented | #257 | A click where no part is keeps a selected sketch selected and drawn (C8, #257) | [3D view](../narrative/architecture/viewport.md) |
| 0.14.11 | 2026-12-18 | implemented | #250 | Label readable over the planes from every side; screen-reader widget kept unseen where the renderer draws into the window (#250) | [3D view](../narrative/architecture/viewport.md) |
| 0.14.1 | 2026-12-18 | implemented | #240 | SketchInPlace takes the pointer on the drawing of a selected sketch (drawingAt): curves within 6 units (curveAt, no construction lines), closed regions (visibleRegionAt), the label, and the rectangle only where the view's pick finds nothing of a body; a face in front wins (isHiddenAt, shared with visibleRegionAt). Hovering draws the curves 3 units in the hover colour and lights nothing of the model; a click selects that sketch alone, Shift+click takes it out, a double-click opens it (openWanted, connected in SketchPart). Test viewport_sketch_place_test clickTheDrawing (TC-6). | [3D view](../narrative/architecture/viewport.md) |
| 0.12.2 | 2026-12-18 | implemented | #229 | SketchInPlace, a ViewLayer below BottomView, draws each selected sketch while none is open: plane rectangle 15 % beyond its shapes (plane colour 12 %, 1 px edge), curves 2 px accent with regions at 15 %, X/Y/normal arrows 40 units at the origin, the hidden parts dashed at 50 % over everything, and a label under the lowest corner (face words from the core view sketch.face_words). The model tree and the Sketches tab share the one selection, Shift+click toggles; Viewport keeps sketch items through a rebuild. At most two sketches at a time (24 layers). Test viewport_sketch_place_test (TC-1 to TC-5, also at 200 %). | [3D view](../narrative/architecture/viewport.md), [Adding a feature](../narrative/architecture/adding-a-feature.md) |
