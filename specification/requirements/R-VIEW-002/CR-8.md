---
id: R-VIEW-002.CR-8
target: R-VIEW-002
kind: correction
version: 0.19.4
date: 2026-12-19
issue: "#267"
summary: "as built (#267): Shift + wheel on macOS pans sideways like a tilt wheel; a tie pans, a zoom follows only the vertical movement, a wheel decides per notch"
from: cf1f19fada81
to: 6e4db0932950
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-Qt on macOS reports the Command key as Control and the Control key as Meta, so C11 names the modifiers Qt reports. Windows and Linux turn Alt + wheel into a sideways step, which is why C10 takes the step from either axis. macOS turns Shift + wheel sideways too, which the zoom already allows for. A wheel turned up with Option turns the view as two fingers dragged to the right do.
+Qt on macOS reports the Command key as Control and the Control key as Meta, so C11 names the modifiers Qt reports. Windows and Linux turn Alt + wheel into a sideways step, which is why C10 takes the step from either axis. macOS turns Shift + wheel sideways too, so there it pans sideways, as a tilt wheel does. A wheel turned up with Option turns the view as two fingers dragged to the right do.
 
@@ -8,3 +8,3 @@
 
-**Drag to orbit (SRC-41).** After testing, a plain left drag orbits, Option (Alt) + left drag pans, and the selection box moves to Shift + left drag (R-VIEW-003.C6); on a trackpad a two-finger drag that begins sideways pans, one that begins up or down zooms, and a mouse wheel's sideways notch pans. Option + left drag no longer copies the middle button: it pans in both styles, so Option + Shift + drag has no meaning of its own. The box gesture is provisional: the developer will decide again with testers' feedback.
+**Drag to orbit (SRC-41).** After testing, a plain left drag orbits, Option (Alt) + left drag pans, and the selection box moves to Shift + left drag (R-VIEW-003.C6); on a trackpad a two-finger drag that begins sideways pans, one that begins up or down zooms, and a mouse wheel's sideways notch pans. As built (#267): a first movement exactly as much sideways as up or down pans; a zoom follows only the up-and-down movement of the fingers, so one that drifts sideways neither pans nor zooms by it; a wheel decides at every notch, by the axis that moved more. Option + left drag no longer copies the middle button: it pans in both styles, so Option + Shift + drag has no meaning of its own. The box gesture is provisional: the developer will decide again with testers' feedback.
 
```
