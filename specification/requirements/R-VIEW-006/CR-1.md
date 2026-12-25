---
id: R-VIEW-006.CR-1
target: R-VIEW-006
kind: revision
version: pending
date: 2026-12-25
issue: "#69"
summary: "as built (#69): the two answers to the hint on hidden depths, what counts as a hidden depth, and that the chip of a section opens its panel"
from: 1d1ad45d98e1
to: b1874e7e0348
---

## Clauses

@ C5 edit
~ A-UI-1 MUST NOT add a feature, change the document or change any export {+or project picture +}because of a section.
@ C7 edit
~ A-UI-1 MUST show that a section is on after its panel is closed, and end it with "Close [-section".-]{+section" in the panel, which the chip opens again.+}

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -9,3 +9,3 @@
 **Given** the box with a section, and a second body completely on the hidden side.
-**When** the hidden body's place is clicked, an STL is exported, the panel is closed with "Done", and the chip's "Close section" is clicked.
+**When** the hidden body's place is clicked, an STL is exported, the panel is closed with "Done", the chip is clicked, and "Close section" is clicked.
 **Then** nothing is selected; the STL equals one exported without a section; the document text and undo list are unchanged; the chip showed "Section on"; and at the end both bodies are whole.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** View ▸ Section slices the view along the front, top or right plane or a picked flat face. The plane can be moved by dragging or by typing an offset, and flipped. Everything on one side is hidden, and the cut faces are filled in the body's colour with diagonal hatching. The slice follows the drag smoothly and is accurate to 0.1 mm for parts up to 500 mm (assumed). Nothing changes in the model, its history or any export. Only what is still visible can be picked. A chip shows that a section is on until "Close section" is clicked.
+**Requirement.** View ▸ Section slices the view along the front, top or right plane or a picked flat face. The plane can be moved by dragging or by typing an offset, and flipped. Everything on one side is hidden, and the cut faces are filled in the body's colour with diagonal hatching. The slice follows the drag smoothly and is accurate to 0.1 mm for parts up to 500 mm (assumed). Nothing changes in the model, its history or any export. Only what is still visible can be picked. When the panel is closed a chip shows that a section is on; a click on it opens the panel again, where "Close section" ends it.
 
```
