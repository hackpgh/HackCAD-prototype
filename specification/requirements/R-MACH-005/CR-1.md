---
id: R-MACH-005.CR-1
target: R-MACH-005
kind: correction
version: pending
date: 2026-12-28
issue: 86
summary: "as built (#86): the clearance, counterbore and head sizes are checked against named sources; a flat head is measured to its sharp edge"
from: a593abbefd43
to: 79d0def6b4fb
---

## Clauses

@ C4 edit
~ A-EVAL-1 MUST make a countersink of 90° for metric and 82° for inch flat heads, as wide as the [-head,-]{+head measured to its sharp edge,+} so that the head is [-flush.-]{+flush or slightly below the face.+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** Choose the screw, and the hole for it follows. A clearance hole comes as Close, Normal or Loose; Normal is the usual one. A counterbore for a socket head screw is as deep as the head is high. A countersink for a flat head is 90° for metric screws and 82° for inch ones, wide enough that the head is flush. Change the screw and all sizes change. Any of them can be typed over and is then marked as the member's own. A head recess that would leave less than 1 mm of material is refused.
+**Requirement.** Choose the screw, and the hole for it follows. A clearance hole comes as Close, Normal or Loose; Normal is the usual one. A counterbore for a socket head screw is as deep as the head is high. A countersink for a flat head is 90° for metric screws and 82° for inch ones, as wide as the head would be with a sharp edge, so a real head, whose edge is a little rounded, is flush or slightly below the face. Change the screw and all sizes change. Any of them can be typed over and is then marked as the member's own; the choice of Close, Normal or Loose and the own sizes are kept with the hole, and choosing another screw brings its standard sizes back. A head recess that would leave less than 1 mm of material is refused.
 
@@ -12,3 +12,12 @@
 
-**Rationale.** SRC-20#p21 says that #10 flat heads are made for 82°. Head sizes come from ISO 4762 and ISO 10642 (metric) and ASME B18.3 (inch); counterbore diameters from DIN 974-1, for example 11 mm for M6. All head and counterbore sizes and the inch clearance holes are **to verify against the standard**. The 1 mm limit is assumed.
+**Rationale.** SRC-20#p21 says that #10 flat heads are made for 82°. The sizes were checked on 2026-12-28, each against a second source where there is one:
+
+- Metric clearance holes: ISO 273:1979, read as IS 1821:1987; no differences.
+- Inch clearance holes: ASME B18.2.8 as a published chart gives it; the standard was not read. Two other tables agree. Older charts have smaller holes.
+- Metric socket heads: ISO 4762:2004, read as IS 2269:2006, the plain head. Knurled heads are up to 0.27 mm wider.
+- Metric counterbores: IS 3406-2:1986, for example 11 mm for M6. DIN 974-1 was not read. The Unbrako guide has other widths, from 0.75 mm less to 0.5 mm more.
+- Metric flat heads: socket flat heads of the Unbrako guide (ISO 10642) from M3; M2 and M2.5 from ISO 2009, read as IS 1365:2005.
+- Inch socket and flat heads: ASME B18.3 as the Unbrako guide gives it; the standard was not read. The inch counterbores are from this guide alone.
+
+The flat heads are those of socket screws. Slotted and cross-recess screws can have other heads, for example 0.385 in instead of 0.411 in for #10; no open source confirmed those, so the member types that size over. The 1 mm limit is assumed.
 
```
