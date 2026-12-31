---
id: R-ELEC-024.CR-1
target: R-ELEC-024
kind: correction
version: pending
date: 2026-12-30
issue: 121
summary: "Mounting plate as built: modules moved too close are pushed apart when the plate is edited, 14 standoffs in TC-3, Enclosure comes with its own issue (#121)"
from: 3527c510025f
to: d875c080a7dc
---

## Clauses

@ C5 edit
~ A-EVAL-1 MUST keep the standoffs under the holes when a module is moved, and grow a Fit to modules plate with [-it.-]{+it; modules that are moved too close to each other afterwards MUST be moved apart when the plate is edited.+}
@ C6 edit
~ A-EVAL-1 MUST give the plate the fabrication process print and [-offer-]{+describe+} it [-to-]{+in+} [-Enclosure-]{+the+} [-like-]{+common form of+} a board, with the ports and warm parts of all its [-modules.-]{+modules, so that Enclosure can take it (#122 builds Enclosure).+}

## Files

```diff
--- a/TC-3.md
+++ b/TC-3.md
@@ -7,2 +7,2 @@
 Qt Test.
-Given a project with the Electronics tool set, when an ESP32 DevKit, two TMC2209 drivers and a buck converter are dragged in and Mounting plate is clicked, then the dialog shows 4 modules and the standoff count equals the sum of their holes (16 with the built-in library), and after OK the tree shows Mounting plate with the print chip.
+Given a project with the Electronics tool set, when an ESP32 DevKit, two TMC2209 drivers and a buck converter are dragged in and Mounting plate is clicked, then the dialog shows 4 modules and the standoff count equals the sum of their holes, with four corner supports for each module that has none (14 with the built-in library: 4 for each of three boards without holes and 2 for the buck converter), and after OK the tree shows Mounting plate with the print chip.
--- a/prose.md
+++ b/prose.md
@@ -4,3 +4,3 @@
 
-Moving a module later moves its standoffs, and a fitted plate grows with it. The plate has the print chip, and Enclosure accepts it like a board.
+Moving a module later moves its standoffs, and a fitted plate grows with it. The plate has the print chip, and is described like a board, so that Enclosure can accept it once that is built (#122). A plate works with modules that are placed in the model; a module that hangs on a joint is refused.
 
```
