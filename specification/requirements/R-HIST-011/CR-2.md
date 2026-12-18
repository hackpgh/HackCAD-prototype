---
id: R-HIST-011.CR-2
target: R-HIST-011
kind: revision
version: 0.12.0
date: 2026-12-17
issue: "#38"
summary: "The two picture buttons are named for what they show: Hide/Show tool pictures on the toolbar, Hide/Show step pictures on the history bar; a low window hides the step pictures and their button (developer's decision of 2026-12-17, #38)"
from: db3e63119a47
to: 2dea66826a9d
---

## Clauses

@ C8 edit
~ A-UI-1 MUST show or hide the pictures by the "Show {+step +}pictures" / "Hide{+ step+} pictures" button at the end of the bar, which is a setting of the member that follows guided mode until it is chosen, and, when they are hidden, show name and value [-only.-]{+only; in a window lower than 640 px at 100 % (scaled with the interface) it MUST show name and value only and hide the button, without changing the setting.+}

## Files

```diff
--- a/TC-4.md
+++ b/TC-4.md
@@ -10,3 +10,3 @@
 
-**When** the bar is captured in colour and in grey; then Hide pictures is clicked.
+**When** the bar is captured in colour and in grey; then Hide step pictures is clicked.
 
```
