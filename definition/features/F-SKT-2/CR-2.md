---
id: F-SKT-2.CR-2
target: F-SKT-2
kind: additive
version: pending
date: 2026-12-25
issue: 338
summary: "A polygon's angle can be changed after it is drawn: C6, AC10 (#338)"
from: 4d0f4718c96f
to: ec6e7bd62edb
---

## Clauses

@ meta.source
- [SRC-41, SRC-15#p14, SRC-16#p12, SRC-18#p18, SRC-18#p19, SRC-18#p33, SRC-20#p7, SRC-20#p8, SRC-22#p7, SRC-24#p8, SRC-24#p10, SRC-24#p11, SRC-25#p4, SRC-27#p10]
+ [SRC-44, SRC-41, SRC-15#p14, SRC-16#p12, SRC-18#p18, SRC-18#p19, SRC-18#p33, SRC-20#p7, SRC-20#p8, SRC-22#p7, SRC-24#p8, SRC-24#p10, SRC-24#p11, SRC-25#p4, SRC-27#p10]
@ C6 edit
~ Must: keep the values a shape was drawn with that its rules do not hold, such as a polygon's number of [-sides,-]{+sides and the angle it stands at,+} as properties of the shape that can be changed after it is drawn [-(SRC-41).-]{+(SRC-41, SRC-44).+}
@ AC10 insert after AC9
+ A hexagon drawn with a corner pointing right is turned by 30° in its properties, so that a flat side is on the right; it keeps its centre, its width and its number of sides, and one undo turns it back (UC-1). (SRC-44)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -7 +7,3 @@
 **Shapes keep what they were drawn with (SRC-41).** Testers found the number of sides of a polygon hard to set: that the fields beside the pointer take typing was not obvious, and a wrong count could only be fixed by drawing again. A polygon now keeps its number of sides and its width as properties, shown when it is selected and changeable at any time. The fields while drawing look like fields, say that they take typing, and the number of sides can be stepped with the arrow keys or small − and + buttons.
+
+**Turning a polygon (SRC-44).** Which way a polygon points could only be chosen while drawing it. Its angle is now a property like its number of sides and its width, so a hexagon for a nut can be set flat side up or corner up afterwards.
```
