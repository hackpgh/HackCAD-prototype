---
id: SCR-SHELL-08.CR-2
target: SCR-SHELL-08
kind: revision
version: pending
date: 2026-12-25
issue: "#63"
summary: "as built (#63): references are listed while their sketch is open; free parts and see-through come with assemblies"
pins: [definition@0.11.2]
from: 17938095da48
to: b67013c5da82
---

## Clauses

@ E2 edit
~ "References" list | the reference overlays | name, source and [-linked state-]{+"linked"+} per [-row-]{+row, or "Source lost" when its source is gone; a list too long for the room above E1 scrolls+}
@ E3 edit
~ Row [-actions-]{+actions:+} [-"Show/Hide"-]{+an+} [-(eye),-]{+eye that hides or shows it,+} "Copy into sketch", "Remove" | — | [-"Copy-]{+references+} [-into-]{+are+} [-sketch" is enabled-]{+listed+} only while [-a-]{+their+} sketch is [-open-]{+open, so all three can always be used+}
@ S4 edit
~ state hidden reference: → its row is grey with a [-crossed-]{+closed+} eye and it still counts in E1
@ I1 replace
- entry: a click on E1, or B
+ entry: a click on E1, B, or View ▸ View status; without a list there is nothing to open and the menu item is grey
@ I2 edit
~ B,{+ a click on E1, a change of tool, or+} the pointer leaving the [-block,-]{+block+} [-or-]{+for+} [-a-]{+150+} [-change of tool-]{+ms+} collapses it
@ I3 edit
~ the state the member last chose {+with I1 or B +}is used when a project [-opens-]{+opens; a collapse by I2's pointer or tool does not change it+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
 The one home for anything unusual about the view. It sits in the lower-right corner, where other overlays (the history preview, a tool's picture) stack above it, so the toolbar and the middle of the model stay free. Later areas add their own counts, such as unmade connections on a proto board.
+
+**As built (#63).** E1 to E3 are built. E4 and E5, and the "2 free" in E1, come with assemblies, so the mockup shows more than the app does today. The dashed line of the pill is whole while the pointer or the keys are on it.
```
