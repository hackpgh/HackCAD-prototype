---
id: R-TYPE-011.CR-1
target: R-TYPE-011
kind: correction
version: 0.11.1
date: 2026-12-17
issue: "#38"
summary: "as built (#38): picture cards 56 x 40 px, the bar 65 px taller (70 px on macOS); compact buttons show the name; hover card under the button; toggle at the right end, hidden below 640 px; sketch bar stays compact; the offer counts the built tools on the bar; a test, not the build, checks pictures and descriptions"
from: e0442c89e941
to: 472eb3064e31
---

## Clauses

@ C1 edit
~ A-UI-1 MUST show each tool as a card with picture, name and description while pictures are shown, on the [-Model, sketch-]{+Model+} and tool-set [-toolbars.-]{+toolbars; the sketch toolbar keeps compact buttons with the card on rest.+}
@ C4 edit
~ A-UI-1 MUST offer once, when every tool on the visible bar{+ (not those in "More ▾" and not tools still to be built)+} has been used at least 20 times, to hide the pictures, and never again after an answer.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** With pictures shown, each tool is a card with a before-and-after picture, its name and a short description; the bar is about 76 px taller. With pictures hidden, tools are compact buttons, and resting the pointer on one for half a second shows the same card. Pictures show by default with guided mode on. Once a member has clicked "Show pictures" or "Hide pictures", that choice applies on every toolbar and on the history timeline. When every tool on the visible bar has been used 20 times, the app offers once to hide the pictures. It never asks again and never switches by itself.
+**Requirement.** With pictures shown, each tool is a card with a before-and-after picture, its name and a short description; the bar is 65 px taller (70 px in the macOS window). With pictures hidden, tools are compact buttons, and resting the pointer on one for half a second shows the same card. Pictures show by default with guided mode on. Once a member has clicked "Show pictures" or "Hide pictures", that choice applies on every toolbar and on the history timeline. When every tool on the visible bar has been used 20 times, the app offers once to hide the pictures. It never asks again and never switches by itself.
 
```
