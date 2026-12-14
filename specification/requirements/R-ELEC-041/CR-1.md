---
id: R-ELEC-041.CR-1
target: R-ELEC-041
kind: revision
version: 0.3.0
date: 2026-12-14
summary: The Genmitsu is out of scope until its controller exists (SRC-32)
from: 66e91765a949
to: 80a9279dbd52
---

## Clauses

(none)

## Files

```diff
--- a/TC-M1.md
+++ b/TC-M1.md
@@ -6,3 +6,3 @@
 
-Manual, on the space's Genmitsu, with a member who knows the machine.
+Manual, on a CNC whose profile is Ready and checked (the Shapeoko until the space adds another), with a member who knows the machine.
 Given the night light promoted and laid out automatically, with the proposed jumper accepted if a connection was open, when it is milled, soldered in the order of its build sheet and plugged in, then a multimeter finds no connection between different nets, the LED turns on when the sensor is covered, and the button toggles it.
```
