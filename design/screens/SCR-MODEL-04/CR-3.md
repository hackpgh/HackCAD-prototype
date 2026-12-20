---
id: SCR-MODEL-04.CR-3
target: SCR-MODEL-04
kind: correction
version: 0.15.5
date: 2026-12-20
issue: "#35"
summary: "as built (#35): the Result / At this step switch in the banner reads the history pictures; the old outline is the lost edges; drags leave the rebuild waiting in the core; tests use a pocket in place of Shell; on release counts only the sketch's own rebuilds"
pins: [definition@0.10.1]
from: eb18ec0d6654
to: 6c2b72899890
---

## Clauses

@ E6 edit
~ Old outline | dashed lines of the [-faces-]{+edges+} [-that-]{+the+} [-changed-]{+part+} [-since-]{+had when+} the sketch was opened{+ and no longer has+} | visible until the sketch is finished.
@ A1 edit
~ the banner is announced when it appears ("Editing step 3 of 9, Sketch 1"); {+the switch (E3), where it shows, and then +}Back to latest [-is-]{+are+} the first [-stop-]{+stops+} in the tab order after the toolbar.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -3 +3,3 @@
 As built, the strip stands above the banner, and a chip finishes the sketch before the step's panel opens, because one tool works at a time; the sketch opens again when the panel closes. A red chip gives the reason beside the chips and in its tooltip, without Fix yet (I4).
+
+As built (#35), the switch is two small buttons, Result and At this step, in the banner before Back to latest, named "Which part shows" for screen readers; each button explains itself in a tooltip. It shows only while the open sketch has steps built on it, and each opening starts at Result. At this step shows the bodies after the step just before the first one built on the sketch, from the pictures of the history, and hides the old outline; the history itself does not move. The old outline is drawn through the part in the colour of the edges and is hidden with the bodies. The spinner on the chips being rebuilt (S3) came with the step editing of #34.
```
