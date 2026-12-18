---
id: R-TYPE-011.CR-2
target: R-TYPE-011
kind: revision
version: 0.12.0
date: 2026-12-17
issue: "#38"
summary: "The two picture buttons are named for what they show: Hide/Show tool pictures on the toolbar, Hide/Show step pictures on the history bar; a low window hides the step pictures and their button (developer's decision of 2026-12-17, #38)"
from: 472eb3064e31
to: 8d3c74bfede9
---

## Clauses

@ C3 edit
~ A-UI-1 MUST show pictures by default while guided mode is on and hide them while it is off, until the member uses "Show {+tool +}pictures" or "Hide{+ tool+} pictures"; from then on the member's choice applies.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -9,3 +9,3 @@
 **Given** a new member.
-**When** the toolbar is read; guided mode is turned off and on; "Hide pictures" is clicked; guided mode is turned off and on; and the pointer rests on Fillet for 400 ms and then 600 ms.
+**When** the toolbar is read; guided mode is turned off and on; "Hide tool pictures" is clicked; guided mode is turned off and on; and the pointer rests on Fillet for 400 ms and then 600 ms.
 **Then** cards show at first, buttons with guided mode off, cards again; after the click, buttons in every case; and Fillet's card shows after 500 ms, not at 400 ms.
--- a/TC-3.md
+++ b/TC-3.md
@@ -9,3 +9,3 @@
 **Given** a project with three features and pictures shown.
-**When** "Hide pictures" is clicked and the app is restarted.
+**When** "Hide tool pictures" is clicked and the app is restarted.
 **Then** the toolbar and the timeline are both compact, before and after the restart.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** With pictures shown, each tool is a card with a before-and-after picture, its name and a short description; the bar is 65 px taller (70 px in the macOS window). With pictures hidden, tools are compact buttons, and resting the pointer on one for half a second shows the same card. Pictures show by default with guided mode on. Once a member has clicked "Show pictures" or "Hide pictures", that choice applies on every toolbar and on the history timeline. When every tool on the visible bar has been used 20 times, the app offers once to hide the pictures. It never asks again and never switches by itself.
+**Requirement.** With pictures shown, each tool is a card with a before-and-after picture, its name and a short description; the bar is 65 px taller (70 px in the macOS window). With pictures hidden, tools are compact buttons, and resting the pointer on one for half a second shows the same card. Pictures show by default with guided mode on. Once a member has clicked "Show tool pictures" or "Hide tool pictures" on the toolbar, or "Show step pictures" or "Hide step pictures" on the history timeline, that choice applies to both. When every tool on the visible bar has been used 20 times, the app offers once to hide the pictures. It never asks again and never switches by itself.
 
```
