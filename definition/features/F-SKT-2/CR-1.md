---
id: F-SKT-2.CR-1
target: F-SKT-2
kind: revision
version: 0.9.0
date: 2026-12-19
issue: "#269"
summary: "SRC-41 (#269): names for parts and sketches (F-APP-6); a polygon keeps its sides as a property and typed fields are plain (F-SKT-2 C6 C7 AC8 AC9); sideways scroll pans, plain drag orbits, Option+drag pans, Shift+drag boxes (F-VIEW-1 C6 C11 AC6 AC16)"
from: 4a416186f8b8
to: 4d0f4718c96f
---

## Clauses

@ meta.source
- [SRC-15#p14, SRC-16#p12, SRC-18#p18, SRC-18#p19, SRC-18#p33, SRC-20#p7, SRC-20#p8, SRC-22#p7, SRC-24#p8, SRC-24#p10, SRC-24#p11, SRC-25#p4, SRC-27#p10]
+ [SRC-41, SRC-15#p14, SRC-16#p12, SRC-18#p18, SRC-18#p19, SRC-18#p33, SRC-20#p7, SRC-20#p8, SRC-22#p7, SRC-24#p8, SRC-24#p10, SRC-24#p11, SRC-25#p4, SRC-27#p10]
@ C6 insert after C5
+ Must: keep the values a shape was drawn with that its rules do not hold, such as a polygon's number of sides, as properties of the shape that can be changed after it is drawn (SRC-41).
@ C7 insert after C6
+ Must: make it plain, while a shape is drawn, that its sizes can be typed (SRC-41).
@ AC8 insert after AC7
+ A hexagon drawn by mistake is turned into an octagon by changing its number of sides in its properties; it keeps its centre and its width, and one undo brings the hexagon back (UC-1). (SRC-41)
@ AC9 insert after AC8
+ While a polygon is drawn, the fields for its sizes look like fields, and a line under them says that a value can be typed and how to move to the next; the number of sides can also be stepped up or down without typing (UC-1). (SRC-41)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 Closed shapes shade, which shows that they can be pushed or pulled into a solid. A helper (construction) line guides other geometry without making a face.
+
+**Shapes keep what they were drawn with (SRC-41).** Testers found the number of sides of a polygon hard to set: that the fields beside the pointer take typing was not obvious, and a wrong count could only be fixed by drawing again. A polygon now keeps its number of sides and its width as properties, shown when it is selected and changeable at any time. The fields while drawing look like fields, say that they take typing, and the number of sides can be stepped with the arrow keys or small − and + buttons.
```
