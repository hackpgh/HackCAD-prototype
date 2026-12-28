---
id: SCR-SKETCH-05.CR-2
target: SCR-SKETCH-05
kind: correction
version: pending
date: 2026-12-27
issue: "#80"
summary: "as built (#80): the panel for text in a sketch"
pins: [definition@0.12.3]
from: 311da6d87332
to: f87250bd695a
---

## Clauses

@ E1 edit
~ Words field | "Type your text" | one [-line;-]{+line of up to 200 characters;+} the canvas shows the outlines as they are typed
@ E5 edit
~ OK and Cancel | fixed labels, at the bottom of the panel | OK places the [-text;-]{+text and ends the tool;+} Cancel leaves the sketch as it [-was-]{+was; the list of rules is hidden while the panel is open+}
@ S2 edit
~ state missing letter: the font lacks a character →{+ its name under the field:+} "ß isn't in this font; shown in the built-in font"
@ I1 edit
~ entry: Text, then click in the [-canvas;-]{+canvas, where another click moves the new text;+} or double-click existing text
@ I3 insert after I2
+ a click on a finished text picks it: dragging moves it, Delete removes it with its line; it is turned by the angle of its line, which takes dimensions and rules like any other
@ A1 replace
- the outlines carry the typed words as their accessible name
+ the text is named by its words wherever the sketch lists it, such as "Text · POCKET"

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1 +1 @@
-The panel of the Text tool, also used to edit words that were placed earlier.
+The panel of the Text tool, also used to edit words that were placed earlier. As built (#80) a text keeps a dashed line under it, from its anchor along the letters: dimensions, rules and the angle go to that line. In a narrow window the panel comes over the view.
```
