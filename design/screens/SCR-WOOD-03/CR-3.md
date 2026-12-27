---
id: SCR-WOOD-03.CR-3
target: SCR-WOOD-03
kind: correction
version: pending
date: 2026-12-27
issue: "#78"
summary: "as built (#78): the test fit runs after each change of a project with joints and tells what a new joint leaves open; gaps up to 2 in; panels of a cabinet are refused; the build order leaves out references and screws of joints; the tool is called Test fit"
pins: [definition@0.12.1]
from: c18aeff75f79
to: aac8e95308f5
---

## Clauses

@ S3 replace
- state gap or overlap after the joint → amber outline with its size and "Fix fit"
+ state gap or overlap after the joint → outline in the view, amber for a gap, red and hatched for an overlap, and in the properties "The joint does not fit" with the largest place, its size and "Fix fit"; further places are counted, "2 more places: open Test fit"
@ I5 edit
~ Fix fit → the part in the joint is resized [-to-]{+until+} [-close-]{+it fits, in one undoable step; when a parameter sets its length+} the [-gap-]{+panel says which, and nothing changes+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,2 +2,4 @@
 
-**As built (#76).** The panel works like those of the other tools: its heading, its fields and "OK" are where they are elsewhere, and the "Joinery" button stands with the model's tools. The view does not pull the parts apart: they are drawn where they are, and the parts of the joint that the wood hides are drawn over them. The result line (E5) appears after OK, when the panel has closed; the mockup shows it below the panel only to give it a place. The state S3 and "Fix fit" (I5) come with F-WOOD-8.
+**As built (#76).** The panel works like those of the other tools: its heading, its fields and "OK" are where they are elsewhere, and the "Joinery" button stands with the model's tools. The view does not pull the parts apart: they are drawn where they are, and the parts of the joint that the wood hides are drawn over them. The result line (E5) appears after OK, when the panel has closed; the mockup shows it below the panel only to give it a place. 
+
+**As built (#78).** The state S3 shows only what the last joint left open: a place that was there when the project was opened is not announced, it stands in the list of Test fit (SCR-WOOD-04). The message goes when the joint fits, and can be closed. In a window so narrow that the properties are folded away, the message waits there, and only the outline with its size stands in the view.
```
