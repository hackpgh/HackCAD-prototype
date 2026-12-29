---
id: R-CAM-004.CR-3
target: R-CAM-004
kind: correction
version: pending
date: 2026-12-28
issue: "#90"
summary: "as built (#90): jobs with the machine by ID and name, the body that is cut and one zero read in each setup; the setup list in the properties panel with buttons for the job; the sources of the Shapeoko's values, and what is still to be compared with the machine"
from: c976810f37a0
to: 641d0825ee21
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -9,3 +9,5 @@
 
-**Rationale.** A guess here can drive a machine into its end stops. So a machine cannot be posted to until its travel and its bit-change commands are entered. The Genmitsu is left out until the space has written its controller (SRC-32). The mill stand tutorial shows a library mill with 11.8 x 7.1 in of travel (SRC-23#p16); that figure is an example, has no Z, and is deliberately not filled in. **The Shapeoko's travel** is the smaller of two published listings, because no source document gives a measured value: 32 x 16 x 3 in (812.8 x 406.4 x 76.2 mm) at [SparkFun](https://www.sparkfun.com/shapeoko-xl-z-plus-no-router-69mm.html), against 33 x 16 x 3 in at [Easel](https://easel.com/partners/machines/carbide3d-shapeoko-3) (both checked 2026-12-14 through search results; no official Carbide 3D data sheet was found). **Assumed:** its hand-switched spindle and hand touch-off. All three must be confirmed on the space's machine before the stage S10 gate.
+**Rationale.** A guess here can drive a machine into its end stops. So a machine cannot be posted to until its travel and its bit-change commands are entered. The Genmitsu is left out until the space has written its controller (SRC-32). The mill stand tutorial shows a library mill with 11.8 x 7.1 in of travel (SRC-23#p16); that figure is an example, has no Z, and is deliberately not filled in. **The Shapeoko's travel** is the smaller of two published listings, because no source document gives a measured value: 32 × 16 × 3 in (812.8 × 406.4 × 76.2 mm) at [SparkFun](https://www.sparkfun.com/shapeoko-xl-z-plus-no-router-69mm.html), against 33 × 16 × 3 in at [Easel](https://easel.com/partners/machines/carbide3d-shapeoko-3) and a cutting area of 33 × 16 in on the maker's own page as it was in [January 2020](https://web.archive.org/web/20200108054859/https://carbide3d.com/shapeoko/) (all read 2026-12-28). **The highest feed**, 5000 mm/min on each axis, is the controller's setting in the [Shapeoko wiki](https://web.archive.org/web/20201111215629/https://wiki.shapeoko.com/index.php/Shapeoko_3) for a machine with a belt on Z; a Z axis with a screw may be slower. **The spindle speed**, 12,000 to 30,000 rpm, is that of the [Carbide Compact Router](https://shop.carbide3d.com/products/carbide-compact-router) (both read 2026-12-28); the machine is sold without a router, and another one has other speeds. **Assumed:** its hand-switched spindle and hand touch-off. **Open:** nobody has compared these values with the space's machine yet. Travel, feeds, router, Z axis, spindle switch and touch-off must be confirmed on it before the first cut (TC-M1).
+
+A profile of the space or of the member takes the place of the shipped one with the same ID as a whole, not value by value, so that a measured machine never keeps a guessed value unseen.
 
```
