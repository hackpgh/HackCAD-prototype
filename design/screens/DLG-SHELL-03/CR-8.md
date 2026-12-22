---
id: DLG-SHELL-03.CR-8
target: DLG-SHELL-03
kind: correction
version: pending
date: 2026-12-22
issue: "#142"
summary: "as built (#142): E1 lists English and each language that has a file, by its own name, enabled with English alone with a tip saying where translation files go; a language reaches what opens afterwards and all windows at the next start; S2 says how much of a language is translated"
pins: [definition@0.11.2]
from: d4db9779949d
to: d2149b35f7eb
---

## Clauses

@ E1 edit
~ Page "Appearance": "Theme" (System, Light, Dark, High contrast), "Interface scale" (100 % to 200 % in steps of 25 %), "Language" {+(English and each language that has a file, each by its own name; enabled with English alone, its tip saying where translation files go) +}| the member's settings | {+theme and scale show at once; +}a{+ language shows in what opens from then on, and the windows open now+} change [-shows -]at [-once-]{+the next start, which the line under it says+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 **Bring a chosen step into view (SRC-42).** E7 switches off the glide of SCR-SHELL-06.I17 for members who prefer the view to stay exactly where they left it. It is on at first, as the other newcomer aids are, and the line under it names Shift+F, which works either way.
+
+**Language (as built, #142).** A language is a translation file in the folder `translations` beside HackCAD or in the member's profile folder; the list shows those found at start. Qt cannot turn every open window into another language at once without each window rebuilding its words, so a change reaches the dialogs and panels opened afterwards, and all of the app at the next start; the line under the field says so, beside S2.
```
