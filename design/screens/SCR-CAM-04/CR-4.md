---
id: SCR-CAM-04.CR-4
target: SCR-CAM-04
kind: revision
version: pending
date: 2026-12-31
issue: "#100"
summary: What HackCAD does not read in the files of a board is named or refused, and what the member has to check before and after the cut is said (#100)
pins: [definition@0.12.4]
from: 748b394fb675
to: 00ece0a07bab
---

## Clauses

@ E6 edit
~ Safety check | fixed text and profile | Eye and ear protection, clamps and screws clear of the path, emergency stop within reach with somebody at it for the whole run, another person present for a first run, when the spindle is switched by hand, and that HackCAD cannot see the blank on the machine or the [-clamps-]{+clamps; for a job with an isolation a second box "For a circuit board": the blank flat and measured, dust extraction and a mask, and the nets tested with a meter afterwards+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -99,2 +99,11 @@
     Text("This job has not been simulated to its end. Simulate it first.")
+    Divider()
+    StateCaption(text: "A job with an isolation has one more box below the safety check:")
+    VStack(alignment: .leading, spacing: 4) {
+      Text("For a circuit board").bold()
+      Text("☐ The blank lies flat, and its thickness is measured if Z is not zeroed on the copper")
+      Text("☐ Glass dust: extraction on and a fitting dust mask; do not blow or sweep it off")
+      Text("☐ Afterwards: test with a meter that no nets touch before you put power on the board")
+    }
+    .padding(8).frame(maxWidth: .infinity, alignment: .leading).border(.black, width: 2)
   }
--- a/prose.md
+++ b/prose.md
@@ -2,2 +2,2 @@
 
-**As built (#96).** The sheet is made from the same answer as the files, so the two cannot disagree. After files were saved it names those files, also when the names were changed because older ones were there. Before that it says that the files are not saved yet. A dry run and a real run have different sheets.
+**As built (#96).** The sheet is made from the same answer as the files, so the two cannot disagree. After files were saved it names those files, also when the names were changed because older ones were there. Before that it says that the files are not saved yet. A dry run and a real run have different sheets. The box for a circuit board came with #100.
```
