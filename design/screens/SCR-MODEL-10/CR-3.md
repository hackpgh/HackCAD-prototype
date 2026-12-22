---
id: SCR-MODEL-10.CR-3
target: SCR-MODEL-10
kind: revision
version: pending
date: 2026-12-22
issue: "#137"
summary: "as built (#137): the diffuser is built (E4 with the edge named by the click and Translucent white, S4 red ghost, I1 four kinds); the Lip tool offers Two bodies you click; the groove of a lip between two bodies has the gap on both sides (C5)"
pins: [definition@0.11.2]
from: 90ab53bbc0b2
to: 2ad0b38bf565
---

## Clauses

@ E9 edit
~ Lip tool | the split,{+ or "Two bodies you click",+} its wall, which half carries the lip, Clearance | for two bodies that are already split; the other half gets the groove.{+ With two bodies, Wall and Lip on are hidden: the first body clicked or selected gets the lip, the second the groove, and the wall is measured along the seam (R-FEAT-034); the hint bar asks for each in turn.+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -76,3 +76,3 @@
           FormLayout {
-            FormRow("Split:") { ComboBox(items: ["Split 1"], currentText: "Split 1") }
+            FormRow("Split:") { ComboBox(items: ["Split 1", "Two bodies you click"], currentText: "Split 1") }
             FormRow("Wall:") { LineEdit("2 mm") }
--- a/prose.md
+++ b/prose.md
@@ -1 +1,4 @@
 Split divides a body; the enclosure runs the whole sequence for a case. Both use the same fields for joining the halves.
+
+As built (#137): the Lip tool's Split list ends with "Two bodies you click", for halves made by hand or brought from
+another tool. Its panel then shows a Bodies row, "Lip on … · groove in …", in place of Wall and Lip on.
```
