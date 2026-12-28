---
id: SCR-LIB-01.CR-9
target: SCR-LIB-01
kind: correction
version: pending
date: 2026-12-28
issue: "#83"
summary: "as built (#83): router bases shelf with screws and holes on the cards, Measure from my plate with holes on a bolt circle or by place, and the Pattern list of the Hole tool"
pins: [definition@0.12.3]
from: 72b74b0b0814
to: cb78d259a3b8
---

## Clauses

@ E2 edit
~ Shelves | a tree: with a tool set chosen in the switcher, its shelves; in Model, those of the project type and of each tool set that is on | for 3D print: Hardware, Printer parts, Storage; Motion and Electronics with their tool sets; "All shelves" at the [-end.-]{+end; for woodworking: Lumber, Sheet goods, Hardware and Router bases, side by side.+}
@ E3 edit
~ Part card | picture, name and the middle one of its sizes;{+ for a part without sizes its screw and number of holes, or its opening;+} in search results also its shelf | click it, or Enter on it, to open its details.
@ E4 edit
~ Details | a page of the rail in place of the cards: name, picture, size [-list,-]{+list (left out for a part without sizes), for a router base or plate its screw, its holes, its bolt circle where it has one and its centre opening,+} the settings of the chosen size, the insert choice, "Dimensions from …" naming the source as plain text, "Back to the parts", and for the admin on a space part with a kept earlier version "Bring back version <n>" | —
@ E7 edit
~ Measure from my plate | button [-on-]{+under the cards of+} the Router bases shelf | opens [-DLG-LIB-03.-]{+DLG-LIB-03; not shown on other shelves or while a search is on.+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -16,3 +16,3 @@
   Label("Library")
-  HStack(spacing: 4) { LineEdit("router base").state(.focused).frame(width: 212).id("E1"); Callout(1) }
+  HStack(spacing: 4) { LineEdit("", placeholderText: "Search parts and sizes").frame(width: 212).id("E1"); Callout(1) }
   HStack(spacing: 4) { HStack(spacing: 4) { PushButton("My library", checked: true); PushButton("Space", checked: true); PushButton("Built-in", checked: true) }.id("E8"); Callout(8) }
@@ -22,3 +22,4 @@
       TreeWidgetItem("Sheet goods")
-      TreeWidgetItem("Hardware", expanded: true) { TreeWidgetItem("Router bases").selected() }
+      TreeWidgetItem("Hardware")
+      TreeWidgetItem("Router bases").selected()
       TreeWidgetItem("All shelves")
@@ -29,5 +30,5 @@
   VStack(alignment: .leading, spacing: 5) {
-    HStack(spacing: 4) { LibCard(picture: "SCR-LIB-01/round.svg", name: "Round base, 4 holes", size: "6 in", selected: true, width: 212).id("E3"); Callout(3) }
-    LibCard(picture: "SCR-LIB-01/compact.svg", name: "Round base, 3 holes", size: "4 in", width: 212)
-    LibCard(picture: "SCR-LIB-01/insert.svg", name: "Insert plate", size: "11 3/4 × 9 1/4 in", width: 212)
+    HStack(spacing: 4) { LibCard(picture: "SCR-LIB-01/insert.svg", name: "Router base Milwaukee, 5 1/2 in circle", size: "#8-32 · 4 holes", selected: true, width: 212).id("E3"); Callout(3) }
+    LibCard(picture: "SCR-LIB-01/compact.svg", name: "My compact router", size: "3 holes", width: 212)
+    LibCard(picture: "SCR-LIB-01/insert.svg", name: "Insert plate Woodhaven 147", size: "Opening 3 5/8 in", width: 212)
   }
@@ -42,6 +43,9 @@
         HStack(spacing: 8) { PushButton("Back to the parts"); Spacer(); Callout(4) }
-        Text("Round base, 4 holes").font(.headline)
-        Image("SCR-LIB-01/round.svg").resizable().frame(width: 120, height: 78)
-        HStack(spacing: 8) { Label("Size:").frame(width: 70); ComboBox(items: ["6 in", "6 1/2 in"], currentText: "6 in").frame(width: 130) }
-        HStack(spacing: 8) { Label("Bolt circle:").frame(width: 70); LineEdit("5 1/2 in").frame(width: 130) }
+        Text("Router base Milwaukee, 5 1/2 in circle").font(.headline)
+        Image("SCR-LIB-01/insert.svg").resizable().frame(width: 120, height: 78)
+        Text("Screw: #8-32")
+        Text("4 holes of 0.177 in")
+        Text("Bolt circle: 5 1/2 in")
+        Text("Centre opening: 2 1/2 in")
+        HStack(spacing: 8) { Label("Depth:").frame(width: 70); LineEdit("3/4 in").frame(width: 130) }
         HStack(spacing: 8) { Label("Insert as:").frame(width: 70); SegmentedControl(items: ["Reference", "Part", "Footprint"], selection: "Footprint").frame(width: 220) }
@@ -62,3 +66,3 @@
         HStack(spacing: 8) { HStack(spacing: 8) { Text("Shared by Ana"); PushButton("Suggest change") }.id("E6"); Callout(6) }
-        Text("Dimensions from the maker's datasheet")
+        Text("Dimensions from JessEm Tool Company, Rout-R-Plate user manual, pages 4 to 6")
         HStack(spacing: 6) { Text("Check against the maker's datasheet before you cut.").font(.caption).foregroundStyle(.secondary).id("E5"); Callout(5) }
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 **While a sketch is open (SRC-44).** A part cannot be inserted into a sketch, but its shape is often just what the sketch needs: the hexagon of a nut, or the slot for one that stands on edge. The details therefore offer the shape in place of the insert choice, with a picture for each side, because which side is meant is easier to see than to say.
+
+**Router bases (SRC-15, SRC-18).** What a member wants to know of a router base is not its size but which screws hold it and where they sit, so the card and the details say that first. A router that is not on the shelf is measured with Measure from my plate, which stands where the member notices that it is missing.
```
