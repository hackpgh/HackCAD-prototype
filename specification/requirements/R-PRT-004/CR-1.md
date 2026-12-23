---
id: R-PRT-004.CR-1
target: R-PRT-004
kind: correction
version: pending
date: 2026-12-23
issue: "#49"
summary: "as built (#49): a filament dropped with Shift colours a face, the slot keys work in the Bodies list, the menu names a slot by number and material, a lost face's slot is no longer drawn and the Print tab names the body; the lists stand in the right panel for now"
from: 683b899926e9
to: 051d4f4acb3d
---

## Clauses

@ C3 edit
~ A-NAME-1 MUST keep a face's slot on the same face after a rebuild; when the face no longer exists, the slot is [-dropped-]{+no longer drawn+} and[- -]{+
~ +}the body is [-listed-]{+named+} in the [-rebuild's-]{+notes+} [-notes.-]{+of the Print tab.+}
@ C6 edit
~ A-UI-1 MUST assign a slot when a filament is dropped on a [-body-]{+body,+} or{+ with Shift held on a+} face, when a [-swatch-]{+slot+} in the body's right-click menu[- -]{+
~ +}is picked, and when a slot number key is pressed with the body [-selected;-]{+selected in the Bodies list;+} each is one undoable step.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** Every body has a filament slot, starting at slot 1. A face can have its own slot, which wins over the body's for that face only. The slot stays on its face when the model is edited; if the face disappears, the slot goes with it and the rebuild says so. Changing to a printer with fewer slots loses nothing: the body is marked "slot 3 is not on this printer". On the Print tab everything is drawn in its slot's colour. Members assign a slot by dragging a filament onto a body or face, picking a swatch in the body's right-click menu, or pressing the slot's number with a body selected. Each way is one step to undo.
+**Requirement.** Every body has a filament slot, starting at slot 1. A face can have its own slot, which wins over the body's for that face only. The slot stays on its face when the model is edited; if the face disappears, its slot is no longer drawn and the Print tab names the body in its notes. The file keeps the slot, so an undo that brings the face back brings its colour back too; a face found again only by a guess keeps its body's colour until it is clicked again. Changing to a printer with fewer slots loses nothing: the body is marked "slot 3 is not on this printer". On the Print tab everything is drawn in its slot's colour. Members assign a slot by dragging a filament onto a body (with Shift held, onto the face under the pointer), picking a slot in the body's right-click menu, or pressing the slot's number with the body selected in the Bodies list. The number keys of the 3D view stay the standard views, so the keys assign slots only in the list. Each way is one step to undo.
 
```
