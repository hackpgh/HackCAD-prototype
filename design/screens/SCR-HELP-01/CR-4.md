---
id: SCR-HELP-01.CR-4
target: SCR-HELP-01
kind: revision
version: pending
date: 2027-01-01
issue: 140
summary: "As built (#140): hints get shorter and go with use, the note on belt tension has a button, and the picture of the spacer plays beside its hint"
pins: [definition@0.12.4]
from: 6d8678be2141
to: 851190394b29
---

## Clauses

@ E2 edit
~ Choice buttons inside the bar | the active tool | up to three small buttons right of the sentence, such as "Yes · No · Always" for "Select the matching one too?"; the tool hears which one is clicked; {+the note on belt tension has "Twang test", which opens the help topic; +}no tool [-offers-]{+asks+} [-choices-]{+a question here+} yet
@ S2 replace
- state learned: the tool was used three times → a short form, such as "Click an edge" (R-TYPE-014; not built yet)
+ state learned: the tool was used three to five times → a short form without the shortcut: the text of the first open step of its card, such as "Click the edges to round", and "Press Enter to finish" when all are done; used six times or more → no hint, except that the short form stays while the tool waits for a click without which it cannot go on; hints of a workspace and of drawing in a sketch do not fade
@ S3 edit
~ state known: guided mode is off → no hint, except where the mode needs [-one;-]{+one,+} [-E2 still shows (counting uses-]{+which+} is [-R-TYPE-014,-]{+then+} [-not-]{+the+} [-built-]{+full+} [-yet)-]{+one however often the tool was used+}
@ S5 edit
~ state illustrated hint: the tool has an animation or a note, such as an eccentric spacer → a small picture plays [-beside-]{+twice left of+} the sentence [-(not-]{+and+} [-built-]{+stays+} [-yet)-]{+at its end, and a click plays it again; it shows with the V-wheel kit that has an eccentric spacer, just inserted or selected while no tool is on; the note on belt tension has no picture+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
 One sentence on what to do next. It also carries small choices that belong to the active tool, so no dialog is needed. Questions and failures are information, not instruction, so they stay after the hints have faded.
+
+**As built (#140).** A hint is what the member learns to do without, so it gets shorter and then goes as the tool is used. Counts belong to the member and are kept for each tool; Help ▸ "Reset hints" starts them again. The hint of the eccentric spacer and the note on belt tension are counted in the same way, by how often such a kit was inserted or such an idler made. The picture of the spacer shows more offset than a real spacer has, so that it can be seen.
```
