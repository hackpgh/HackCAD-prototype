---
id: SCR-HELP-04.CR-2
target: SCR-HELP-04
kind: revision
version: pending
date: 2026-12-30
issue: "#139"
summary: "Tutorials as built: one action at a time with a ring and an arrow, the way back from elsewhere, continue or start again; tests play the built-in tutorials (#139)"
pins: [definition@0.12.4]
from: dc1240cda709
to: e18d954f27e3
---

## Clauses

@ E1 edit
~ Panel with the tutorial's name, progress [-("4-]{+("2+} of [-10")-]{+8", a bar)+} and time left{+ ("9 min left")+} | the tutorial file | docked at the right, above the [-properties-]{+properties; over the view while the right side is folded away+}
@ E2 edit
~ Step text: what {+the step makes, the one action +}to do{+ now ("→ Press Finish sketch.")+} and one line on why{+ ("Why: …")+} | the tutorial file | the [-step's-]{+action changes as the member goes on; its+} control [-is-]{+has+} [-ringed-]{+a ring and an arrow+} in the [-window-]{+window, in a dialog too+}
@ E3 edit
~ "Show me" button | — | [-plays the step as -]a [-short-]{+drawn+} [-animation-]{+hand shows+} over the window {+where to click and what to type for the action, +}without doing it
@ E4 edit
~ "Back" and "Skip step" buttons | — | "Skip step" does the step for the [-member-]{+member; "Back" shows an earlier step again and undoes nothing+}
@ S1 edit
~ state step done: → a check [-mark,-]{+mark with the name of the step,+} and the next step appears by [-itself-]{+itself; while an earlier step shows, "Skip step" is "Next"+}
@ S3 edit
~ state finished: → "You made a phone stand" with "Export it", "Start your own" and "Try [-another"-]{+another"; "Leave tutorial" is "Close"+}
@ S4 edit
~ state returning: the tutorial was left part-way → SCR-SHELL-01 shows "Continue · [-4-]{+2+} of [-10"-]{+8" and "Start again"+}
@ S5 insert after S4
+ state elsewhere: the control of the action cannot be used now (another workspace, a side of the part that is not seen, a timeline that is rolled back) → the action says the way back to it, and that is ringed
@ A1 edit
~ step text is announced when it changes; the ringed control can be focused with [-Ctrl/Cmd+J-]{+Ctrl/Cmd+J, except in a dialog that waits for an answer+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -22,4 +22,4 @@
       HStack(spacing: 8) { Text("Make a phone stand").font(.headline); Callout(1) }
-      HStack { Text("4 of 10"); Spacer(); Text("6 min left").foregroundStyle(.secondary) }
-      ProgressBar(value: 40, textVisible: false)
+      HStack { Text("2 of 8"); Spacer(); Text("9 min left").foregroundStyle(.secondary) }
+      ProgressBar(value: 12, textVisible: false)
     }
@@ -28,4 +28,6 @@
       VStack(alignment: .leading, spacing: 5) {
-        Text("Type 60 in Distance, then press Enter").bold()
-        Text("Why: 60 mm is wide enough to hold a phone steady").foregroundStyle(.secondary)
+        Text("✓ Draw the outline of the stand").foregroundStyle(.secondary)
+        Text("Pull the outline up to a block").bold()
+        Text("→ Type 25 for the height and press Enter.")
+        Text("Why: Extrude gives a flat outline a height. Now it is a body that can be printed.").foregroundStyle(.secondary)
       }
@@ -44,3 +46,3 @@
       FormRow("Profile:") { LineEdit("1 region") }
-      FormRow("Distance:") { LineEdit("60 mm").state(.focused).highlight(color: .blue) }
+      FormRow("Distance:") { LineEdit("25 mm").state(.focused).highlight(color: .blue) }
       FormRow("Direction:") { ComboBox(items: ["One side", "Symmetric", "Two distances"], currentText: "One side") }
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
-A real project built in the real window, one step at a time. It uses the member's own clicks, so what is learned carries over directly. Ctrl/Cmd+J for jumping to the ringed control is assumed.
+A real project built in the real window, one step at a time. It uses the member's own clicks, so what is learned carries over directly. The ring is never the only sign: an arrow stands beside it and the text names the control.
+
+Each tutorial has a project and a file of its own, so the member's work is not touched. When the member opens another project the tutorial ends, and the start screen offers to continue.
```
