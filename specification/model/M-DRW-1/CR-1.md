---
id: M-DRW-1.CR-1
target: M-DRW-1
kind: correction
version: 0.21.1
date: 2026-12-25
issue: 354
summary: Fields of a sheet as stored (#354)
from: b86e25f3a5af
to: a3187e9c7493
---

## Clauses

@ F4 edit
~ template: [-string-]{+enum+} — [-title-]{+plain,+} [-block-]{+shop,+} [-and-]{+woodworking+} [-border,-]{+or+} [-from the type profile-]{+casting+}
@ F5 replace
- views: list<View> — source, direction or section line, scale, position and hidden-line setting
+ views: list<View> — kind (front, top, right, bottom, iso, section-A, detail-B), position, own scale, whether hidden lines, smooth edges and reference bodies are drawn, whether it was dragged out of line, and of a section or a detail where it is taken
@ F6 replace
- annotations: list<Annotation> — dimensions, hole table, datum labels, tolerance symbols and notes, each tied to model references
+ dimensions: list<Dimension> — each in one view, with anchors on persistent names of edges and corners, the model dimensions it came from, its turn, where its label stands and the value it measured last
@ F7 insert after F6
+ name: string — such as Sheet 1
@ F8 insert after F7
+ portrait: bool — otherwise the sheet is landscape
@ F9 insert after F8
+ scale: number — paper per model, as the title block gives it
@ F10 insert after F9
+ holeTables: list<HoleTable> — at most one per view: its place, the point picked as 0,0 and the tags given to holes, also to ones that are gone
@ F11 insert after F10
+ cells: map · optional — the title-block cells the member typed
@ F12 insert after F11
+ drawnBy: string — the member who made the sheet
@ F13 insert after F12
+ changed: date — the day the sheet was last changed
@ F14 insert after F13
+ depthHintOff: bool · optional — the hint about hidden depths was closed on this sheet
@ F15 insert after F14
+ parts: list<PartID> — what the views show; a deleted part stays named

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
 One sheet of paper: its size, the views placed on it, and the notes and dimensions added to them. Views point at the model and are redrawn when it changes; nothing here is a copy of geometry (SRC-15#p47).
+
+The lines of a view are never stored: they are computed from the bodies. Notes, datum labels and tolerance frames are not stored yet.
```
