---
id: SCR-CAM-01.CR-9
target: SCR-CAM-01
kind: correction
version: pending
date: 2026-12-30
issue: "#427"
summary: "as built (#427): the line about earlier cuts names several cuts together and says when the thickness is not certain"
pins: [definition@0.12.4]
from: be175e79ae15
to: 937499ee21c6
---

## Clauses

@ S8 edit
~ state earlier cuts count: a setup before makes the blank thinner, cuts the zero away or takes tabs off → an amber line above that of the selected cut while the setup or one of its cuts is chosen, such as "Cut first what comes before: Face in setup A takes 3 mm off the blank. This setup counts on the 12 mm that are left."; {+several cuts that do it together are named together; where the thickness cannot be told, the line says why, on which thickness the setup counts, how thin or thick the blank may be and "Measure it before you cut."; +}the blank in the view has the thickness that [-is-]{+the+} [-left-]{+setup counts on+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -9 +9,3 @@
 **As built (#425).** A setup counts on what the setups before leave of the blank. That is an assumption, because the program does not know what was really cut. So the setup says what has to be cut first and how thick the blank is then (S8).
+
+**As built (#427).** All cuts of the setups before count together, not only one over the whole face. Sometimes the program cannot tell how thick the blank is, for example when only a strip at one edge stands higher. Then the line says so, and asks to measure instead of naming a number that may be wrong (S8).
```
