---
id: SCR-LIB-01.CR-5
target: SCR-LIB-01
kind: revision
version: pending
date: 2026-12-25
issue: 340
summary: "With a sketch open the details offer the part's shape: E9, S6, I5 (#340)"
pins: [definition@0.11.2]
from: 0537c028b1e8
to: 22372232f3dc
---

## Clauses

@ meta.serves
- [F-LIB-1, F-LIB-3 (E6 E8 S4 S5)]
+ [F-LIB-1, F-LIB-3 (E6 E8 S4 S5), F-SKT-13 (E9 S6 I5)]
@ meta.satisfies
- [F-LIB-1.AC1, F-LIB-1.AC4, F-LIB-1.AC7, F-LIB-3.AC1]
+ [F-LIB-1.AC1, F-LIB-1.AC4, F-LIB-1.AC7, F-LIB-3.AC1, F-SKT-13.AC1, F-SKT-13.AC2, F-SKT-13.AC4]
@ meta.source
- [SRC-15#p18, SRC-15#p51, SRC-16#p5, SRC-16#p14, SRC-18#p34, SRC-18#p40]
+ [SRC-44, SRC-15#p18, SRC-15#p51, SRC-16#p5, SRC-16#p14, SRC-18#p34, SRC-18#p40]
@ E9 insert after E8
+ Shape for the sketch | in E4 in place of the insert choice, only while a sketch is open | "Seen from" with three pictures of the part's outline at the chosen size: Top, Front, Side; the tick "With inner edges", off at first; then the buttons Add to this sketch and Show as reference, and the line "Only its shape comes in, the part is not added to the project".
@ S6 insert after S5
+ shape not available: a side from which the part has no outline that can be used is grey, with the reason as its hover text; a shape with curves that cannot have rules comes in held together as one, and a line says so.
@ I5 insert after I4
+ while a sketch is open: Add to this sketch or Show as reference in E9 puts the shape on the pointer, held at the part's centre; it snaps to points of the sketch and to its origin; R turns it by 90°, M mirrors it, a click or Enter places it and Esc leaves it out; a card dragged onto the canvas asks first (DLG-SKETCH-05); double-click a card opens its details; the picked size and side are kept for the next time in the same sketch.

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -45,2 +45,10 @@
         HStack(spacing: 8) { Label("Insert as:").frame(width: 70); SegmentedControl(items: ["Reference", "Part", "Footprint"], selection: "Footprint").frame(width: 220) }
+        VStack(alignment: .leading, spacing: 5) {
+          HStack(spacing: 6) { Text("With a sketch open, in place of Insert as:").font(.caption).foregroundStyle(.secondary); Callout(9) }
+          HStack(spacing: 8) { Label("Seen from:").frame(width: 70); SegmentedControl(items: ["Top", "Front", "Side"], selection: "Top").frame(width: 220) }
+          CheckBox("With inner edges")
+          HStack(spacing: 6) { PushButton("Add to this sketch"); PushButton("Show as reference") }
+          Text("Only its shape comes in, the part is not added to the project").font(.caption)
+        }
+        .padding(5).border(.separator).cornerRadius(3).id("E9")
         Text("Dimensions from the maker's datasheet")
--- a/prose.md
+++ b/prose.md
@@ -3 +3,3 @@
 The details of a part open inside the rail, in place of the cards, so the viewport stays clear; "Back to the parts" returns to the same list. The source of the dimensions is plain text, never a link: a library file that holds a link is not read at all.
+
+**While a sketch is open (SRC-44).** A part cannot be inserted into a sketch, but its shape is often just what the sketch needs: the hexagon of a nut, or the slot for one that stands on edge. The details therefore offer the shape in place of the insert choice, with a picture for each side, because which side is meant is easier to see than to say.
```
