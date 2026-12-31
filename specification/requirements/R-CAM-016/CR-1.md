---
id: R-CAM-016.CR-1
target: R-CAM-016
kind: correction
version: pending
date: 2026-12-30
issue: "#93"
summary: "as built (#93): the sentences stand beside the names of the operations in the window and not in the help, pin holes have one too, and the toolbar shows it for the types that have a tool there"
from: c8d9cc93d4dc
to: 488b3aaec002
---

## Clauses

@ meta.constrained_by
- [A-UI-1, A-HELP-1]
+ [A-UI-1]
@ C1 edit
~ [-A-HELP-1-]{+A-UI-1+} MUST hold one sentence of at most 90 characters for each of: Face, Pocket, Contour, Drill, Peck drill, Spot, Bore, Tap, Countersink, Engrave, V-carve, Relief rough, Relief finish, {+Pin holes, +}Isolation and Outline.
@ C2 edit
~ A-UI-1 MUST show that sentence under the name in the operation panel and, on hover or keyboard focus, in the [-toolbar.-]{+toolbar for every type that has a tool there.+}
@ C3 edit
~ [-A-HELP-1-]{+A-UI-1+} MUST keep the sentences in the translatable strings.
@ C4 edit
~ [-A-HELP-1-]{+A-UI-1+} MUST have one for every operation type.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -6,3 +6,3 @@
 
-**Runner.** GoogleTest (core)
+**Runner.** Qt Test (shell)
 
--- a/prose.md
+++ b/prose.md
@@ -2,8 +2,8 @@
 
-- The help engine must hold one sentence of at most 90 characters for each of: Face, Pocket, Contour, Drill, Peck drill, Spot, Bore, Tap, Countersink, Engrave, V-carve, Relief rough, Relief finish, Isolation and Outline.
-- The app window must show that sentence under the name in the operation panel and, on hover or keyboard focus, in the toolbar.
-- The help engine must keep the sentences in the translatable strings, and must have one for every operation type.
+- The app window must hold one sentence of at most 90 characters for each of: Face, Pocket, Contour, Drill, Peck drill, Spot, Bore, Tap, Countersink, Engrave, V-carve, Relief rough, Relief finish, Pin holes, Isolation and Outline.
+- The app window must show that sentence under the name in the operation panel and, on hover or keyboard focus, in the toolbar for every type that has a tool there.
+- The app window must keep the sentences in the translatable strings, and must have one for every operation type.
 
-**Rationale.** Bore, tap and helical are machining terms (UF-45, SRC-22#p22). The length limit is assumed, to fit one line.
+**Rationale.** Bore, tap and helical are machining terms (UF-45, SRC-22#p22). The length limit is assumed, to fit one line. The sentences stand beside the names of the operations, so that both change together. Peck drill has no tool in the toolbar, because Drill comes up by itself where a hole is deep.
 
-**Verification.** GoogleTest goes through the operation types; Qt Test reads the panel and the toolbar. A member can read what Bore means without leaving the panel.
+**Verification.** Qt Test goes through the operation types of the interface description and reads the panel and the toolbar. A member can read what Bore means without leaving the panel.
```
