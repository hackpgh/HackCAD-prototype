---
id: DLG-SHELL-03.CR-3
target: DLG-SHELL-03
kind: revision
version: 0.5.0
date: 2026-12-14
summary: "SRC-34 (developer prompt 2026-12-14): Navigation page lists the scroll and trackpad gestures and warns about macOS Zoom on Control + scroll (E2)"
pins: [definition@0.4.0]
from: 4f8ecff6e6ea
to: 99c58365aa92
---

## Clauses

@ meta.satisfies
- [F-APP-5.AC5, F-TYPE-4.AC3]
+ [F-APP-5.AC5, F-TYPE-4.AC3, F-VIEW-1.AC6]
@ meta.source
- [SRC-16#p3, SRC-16#p10, SRC-16#p11, SRC-16#p35, SRC-15#p58]
+ [SRC-16#p3, SRC-16#p10, SRC-16#p11, SRC-16#p35, SRC-15#p58, SRC-34]
@ E2 replace
- Page "Navigation": "SketchUp style" / "Fusion style" | the member's settings | a picture shows the mouse buttons for each
+ Page "Navigation": "SketchUp style" / "Fusion style" | the member's settings | a picture shows the mouse buttons for each; below them, a table "Scroll and trackpad" lists what plain scrolling, Option (Alt) + scrolling, Control + scrolling, a pinch and Option (Alt) + left drag do (SCR-SHELL-06.I8, SCR-SHELL-06.I9), the same in both styles; on macOS a last line says "If macOS Zoom is set to use Control with scrolling, macOS takes that gesture first. Change it in System Settings › Accessibility › Zoom, or pan with the Pan button."

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
 One place for choices that follow the member (appearance, navigation, learning) or the computer (folders, network). A command search result for a setting opens its page with the control focused.
+
+The Navigation page also tells members what scrolling does with each modifier, because the modifiers cannot be discovered by looking at the viewport, and warns Mac users about the one system setting that can take Control + scroll away from the app (SRC-34).
```
