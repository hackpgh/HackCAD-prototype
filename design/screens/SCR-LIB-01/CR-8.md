---
id: SCR-LIB-01.CR-8
target: SCR-LIB-01
kind: clarification
version: 0.17.1
date: 2026-12-25
issue: "#354"
summary: "design audit (#354): brought in line with the built app: missing relations, stale steps and mockups"
pins: [definition@0.12.1]
from: 9af02b8b9460
to: 72b74b0b0814
---

## Clauses

@ meta.satisfies
- [F-LIB-1.AC1, F-LIB-1.AC4, F-LIB-1.AC7, F-LIB-3.AC1, F-SKT-13.AC1, F-SKT-13.AC2, F-SKT-13.AC4]
+ [F-LIB-1.AC1, F-LIB-1.AC4, F-LIB-1.AC7, F-LIB-3.AC1, F-SKT-13.AC1, F-SKT-13.AC2, F-SKT-13.AC4, F-SKT-13.AC3, F-SKT-13.AC6, F-SKT-13.AC7, F-SKT-13.AC8]
@ I5 edit
~ while a sketch is open: Add to this sketch or Show as reference in E9 puts the shape on the pointer, held at the part's centre; it snaps to points of the sketch and to its origin; R turns it by 90°, M mirrors it, a click or Enter places it {+as one step of undo +}and Esc leaves it out; a card dragged onto the canvas asks first (DLG-SKETCH-05); double-click a card opens its details; the picked size and side are kept for the next time in the same sketch.

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -38,6 +38,8 @@
     Viewport(picture: "SCR-LIB-01/viewport.svg", cube: "shared/cube-iso.svg")
-    At(x: 8, y: 190) { Popup(width: 330, edge: .blue) {
-      VStack(alignment: .leading, spacing: 9) {
-        HStack(spacing: 8) { Text("Round base, 4 holes").font(.headline); Spacer(); Callout(4) }
-        Image("SCR-LIB-01/round.svg").resizable().frame(width: 180, height: 116)
+    At(x: 8, y: 8) { Popup(width: 330, edge: .blue) {
+      VStack(alignment: .leading, spacing: 5) {
+        Text("In the rail, in place of the cards, after a click on one:").font(.caption).foregroundStyle(.secondary)
+        HStack(spacing: 8) { PushButton("Back to the parts"); Spacer(); Callout(4) }
+        Text("Round base, 4 holes").font(.headline)
+        Image("SCR-LIB-01/round.svg").resizable().frame(width: 120, height: 78)
         HStack(spacing: 8) { Label("Size:").frame(width: 70); ComboBox(items: ["6 in", "6 1/2 in"], currentText: "6 in").frame(width: 130) }
@@ -45,3 +47,3 @@
         HStack(spacing: 8) { Label("Insert as:").frame(width: 70); SegmentedControl(items: ["Reference", "Part", "Footprint"], selection: "Footprint").frame(width: 220) }
-        VStack(alignment: .leading, spacing: 5) {
+        VStack(alignment: .leading, spacing: 4) {
           HStack(spacing: 6) { Text("With a sketch open, in place of Insert as:").font(.caption).foregroundStyle(.secondary); Callout(9) }
@@ -49,5 +51,5 @@
           HStack(alignment: .top, spacing: 6) {
-            VStack(spacing: 3) { Image("SCR-LIB-01/seen-top.svg").resizable().frame(width: 64, height: 44); PushButton("Top", checked: true).frame(width: 70) }
-            VStack(spacing: 3) { Image("SCR-LIB-01/seen-front.svg").resizable().frame(width: 64, height: 44); PushButton("Front").frame(width: 70) }
-            VStack(spacing: 3) { Image("SCR-LIB-01/seen-front.svg").resizable().frame(width: 64, height: 44); PushButton("Side").frame(width: 70) }
+            VStack(spacing: 2) { Image("SCR-LIB-01/seen-top.svg").resizable().frame(width: 40, height: 28); PushButton("Top", checked: true).frame(width: 60) }
+            VStack(spacing: 2) { Image("SCR-LIB-01/seen-front.svg").resizable().frame(width: 40, height: 28); PushButton("Front").frame(width: 60) }
+            VStack(spacing: 2) { Image("SCR-LIB-01/seen-front.svg").resizable().frame(width: 40, height: 28); PushButton("Side").frame(width: 60) }
           }
@@ -58,6 +60,6 @@
         .padding(5).border(.separator).cornerRadius(3).id("E9")
+        HStack(spacing: 8) { Spacer(); PushButton("Insert") }
+        HStack(spacing: 8) { HStack(spacing: 8) { Text("Shared by Ana"); PushButton("Suggest change") }.id("E6"); Callout(6) }
         Text("Dimensions from the maker's datasheet")
         HStack(spacing: 6) { Text("Check against the maker's datasheet before you cut.").font(.caption).foregroundStyle(.secondary).id("E5"); Callout(5) }
-        Divider()
-        HStack(spacing: 8) { HStack(spacing: 8) { Text("Shared by Ana"); PushButton("Suggest change") }.id("E6"); Callout(6) }
       }
```
