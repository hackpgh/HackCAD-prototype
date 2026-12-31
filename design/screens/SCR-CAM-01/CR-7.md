---
id: SCR-CAM-01.CR-7
target: SCR-CAM-01
kind: revision
version: pending
date: 2026-12-30
issue: "#425"
summary: "as built (#425): a setup starts from the blank as the setups before leave it, and says what has to be cut first"
pins: [definition@0.12.4]
from: ba7b560f0ce6
to: 716d470e7e07
---

## Clauses

@ S8 insert after S7
+ state earlier cuts count: a setup before makes the blank thinner, cuts the zero away or takes tabs off → an amber line above that of the selected cut while the setup or one of its cuts is chosen, such as "Cut first what comes before: Face in Setup A takes 3 mm off the blank. This setup counts on the 12 mm that are left."; the blank in the view has the thickness that is left

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -7 +7,3 @@
 **As built (#93).** Every cut from the top has a toolpath and a tool of its own, now also spot drilling, tapping and countersinking. There is no tool for peck drilling, because Drill lifts a deep hole's chips out by itself. Pin holes have no toolpath yet: how deep they go into the board under the blank is not settled. Reliefs follow with #94.
+
+**As built (#425).** A setup counts on what the setups before leave of the blank. That is an assumption, because the program does not know what was really cut. So the setup says what has to be cut first and how thick the blank is then (S8).
```
