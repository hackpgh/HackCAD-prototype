---
id: DLG-SHELL-03.CR-5
target: DLG-SHELL-03
kind: revision
version: 0.15.0
date: 2026-12-19
issue: "#271"
summary: "SRC-42 (#271, #272): a chosen step glides to the middle of the 3D view, never closer (SCR-SHELL-06 S8 I17, SCR-MODEL-02 I1); Bring into view, Shift+F (SCR-SHELL-06 E14 I18, I7); setting to turn it off (DLG-SHELL-03 E7); UC-MODEL-14"
pins: [definition@0.10.0]
from: 555373c63810
to: 93a39e212cba
---

## Clauses

@ meta.serves
- [F-APP-5, F-TYPE-4 (E3), F-VIEW-1 (E2), F-APP-3 (E5)]
+ [F-APP-5, F-TYPE-4 (E3), F-VIEW-1 (E2 E7), F-APP-3 (E5)]
@ meta.satisfies
- [F-APP-5.AC5, F-TYPE-4.AC3, F-VIEW-1.AC6, F-VIEW-1.AC16]
+ [F-APP-5.AC5, F-TYPE-4.AC3, F-VIEW-1.AC6, F-VIEW-1.AC16, F-VIEW-1.AC19]
@ meta.source
- [SRC-41, SRC-16#p3, SRC-16#p10, SRC-16#p11, SRC-16#p35, SRC-15#p58, SRC-34]
+ [SRC-42, SRC-41, SRC-16#p3, SRC-16#p10, SRC-16#p11, SRC-16#p35, SRC-15#p58, SRC-34]
@ E7 insert after E6
+ Checkbox "Bring a chosen step into view" on page "Navigation", under the table "Mouse and trackpad" | the member's setting | checked at first; below it the line "When you choose a step, the view moves to it without zooming in. Shift+F does it any time."; unchecked, choosing a step leaves the view where it is

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -3 +3,3 @@
 The Navigation page also tells members what scrolling does with each modifier, because the modifiers cannot be discovered by looking at the viewport, and warns Mac users about the one system setting that can take Control + scroll away from the app (SRC-34).
+
+**Bring a chosen step into view (SRC-42).** E7 switches off the glide of SCR-SHELL-06.I17 for members who prefer the view to stay exactly where they left it. It is on at first, as the other newcomer aids are, and the line under it names Shift+F, which works either way.
```
