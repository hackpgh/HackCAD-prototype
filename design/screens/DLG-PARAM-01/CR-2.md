---
id: DLG-PARAM-01.CR-2
target: DLG-PARAM-01
kind: correction
version: 0.8.6
date: 2026-12-16
issue: "#22"
summary: "as built (#22): keys of a new row, order and groups in the menu, what stays when the panel closes; only Variants and the links to profiles still wait"
pins: [definition@0.4.3]
from: c54a866293b9
to: e2fec8236b13
---

## Clauses

@ E2 edit
~ Value field | pre-filled with the size the field had before | accepts a number, a unit or a [-formula-]{+formula; for Make parameter it is a text, because the size does not change, with "3 sizes will use it" below it when there are several+}
@ E4 edit
~ Create and Cancel | fixed labels | Create is the default; Cancel returns to the [-field-]{+field; without a value or a name it says "Give r_side a value first" or "Give it a name first"+}
@ S1 edit
~ state name taken: → "wall exists already (2 mm)", with Use it and Pick another [-name-]{+name; Use it is disabled with the reason when that is another kind of value+}
@ S2 edit
~ state name not allowed: → [-"Names-]{+what+} [-start-]{+is wrong, with a suggestion: "A name starts+} with a letter [-and-]{+A to Z. You could+} use [-letters, numbers and _", with a suggestion-]{+walls"+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -26,3 +26,3 @@
         HStack(spacing: 8) { Label("Name:").frame(width: 46); LineEdit("corner_radius").state(.focused).frame(width: 150).id("E3"); Callout(3) }
-        HStack(spacing: 8) { Label("Value:").frame(width: 46); LineEdit("6 mm").frame(width: 150) }
+        HStack(spacing: 8) { Label("Value:").frame(width: 46); Text("6 mm") }
         HStack(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("Create", default: true) }
```
