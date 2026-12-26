---
id: SCR-WOOD-01.CR-2
target: SCR-WOOD-01
kind: revision
version: pending
date: 2026-12-26
issue: "#73"
summary: "as built (#73): the lumber and sheet goods library, the stock of a project, and the way to a stock from the Parameters panel"
pins: [definition@0.12.1]
from: 67daf9ff5d20
to: 640570213b98
---

## Clauses

@ E1 edit
~ Stock cards | shelves "Lumber" and "Sheet goods"{+ of the library, and its search+} | name, true size underneath ("Plywood, 3/4 in (birch)" over "actual 0.71 in · 48 × 96"), picture{+ in the colour of the wood+}
@ E2 edit
~ Use this stock | on every card{+ and in the panel+} | makes it the stock of the selected [-part,-]{+parts,+} or of the parts drawn [-next-]{+next; in an empty project the board also lies at the origin+}
@ E3 edit
~ Set as project stock | card menu and panel | new wood bodies start with {+it; off for the stock that is +}it{+ already+}
@ E4 edit
~ Mill to | panel of rough lumber |{+ "Leave it rough",+} "Thickness" with "3/4", or "Square" with a size or parameter
@ E5 replace
- Stock list | the project's stocks | rough and milled size, number of parts, "project stock" mark
+ Stock list | card "Stock" in the upper left corner of the view | the project's stocks: rough and milled size, number of parts, the marks "✓ project stock", "parts drawn next" and "at the origin"; a click on a row opens its panel, the heading folds the list, "Take the board away" removes the one at the origin
@ E6 replace
- Edit sizes | panel | fields for actual thickness, width and length, with "Reset to library"
+ Edit sizes | panel | fields "Actual thickness", "Width" and "Length", "Keep in" with "This project only", "My library" and "Everyone in the space", "Save sizes" (or Enter in a field), and "Reset to library", which reads "Remove" for a stock that was added by hand
@ E7 insert after E6
+ New stock | panel, under the sizes | a name and "Add as new stock": like the stock shown, with the sizes in the fields, in the library that "Keep in" names, else in "My library"
@ E8 insert after E7
+ About the stock | top of the panel | true size, what it is sold as, whether it has grain, where the sizes come from (with a link to the standard) and what to know before relying on them
@ S2 edit
~ state edited: an actual size differs from the library → "edited · library says 23/32 in" [-beside-]{+under+} [-it-]{+the fields+}
@ S3 edit
~ state error: a size is 0 or milled size is larger than rough → red [-field,-]{+field or line,+} "A board can't be milled thicker than it is"
@ S4 insert after S3
+ state not used: the project does not use the rough board shown → Mill to is off, "Use this stock first: the milled size belongs to the project"
@ I1 edit
~ double-click a [-card-]{+card, or Enter on it+} → same as E2
@ I2 edit
~ drag a card into the view → places a sheet or board at the [-origin-]{+origin, for the parts drawn next+}
@ I4 insert after I3
+ Esc, or selecting something in the model → the panel of the stock closes
@ I5 insert after I4
+ click a card, a row of E5 or "From" in SCR-PARAM-01.E6 → opens the panel of that stock

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -5,3 +5,3 @@
 
-AppWindow(selected: "Walnut 4/4, rough", hint: "Double-click a card to use its stock, or drag it into the view") tools: {
+AppWindow(selected: "Walnut 4/4", hint: "Double-click a card to use its stock, or drag it into the view") tools: {
   WoodTools()
@@ -22,9 +22,7 @@
     Text("▾ Lumber").bold()
-    StockCard(picture: "SCR-WOOD-01/walnut.svg", name: "Walnut 4/4, rough", size: "actual 1 1/16 in · 8 × 96", selected: true)
+    StockCard(picture: "SCR-WOOD-01/walnut.svg", name: "Walnut 4/4", size: "actual 1 in · 6 × 96", selected: true)
     HStack(spacing: 6) { PushButton("Use this stock", default: true).id("E2"); Callout(2); Spacer() }
-    StockCard(picture: "SCR-WOOD-01/maple.svg", name: "Maple 12/4, rough", size: "actual 3 in · 6 × 96")
+    StockCard(picture: "SCR-WOOD-01/maple.svg", name: "Maple 12/4", size: "actual 3 in · 6 × 96")
     HStack { PushButton("Use this stock"); Spacer() }
-    Text("▾ Sheet goods").bold()
-    StockCard(picture: "SCR-WOOD-01/plywood.svg", name: "Plywood, 3/4 in (birch)", size: "actual 0.71 in · 48 × 96")
-    HStack { PushButton("Use this stock"); Spacer() }
+    Text("▸ Sheet goods").bold()
     Text("▸ Hardware").bold()
@@ -36,8 +34,9 @@
     VStack { Floating(width: 560) {
-      HStack(spacing: 8) { Text("Stock").font(.headline); Callout(5) }
+      HStack(spacing: 8) { Text("▾ Stock"); Callout(5) }
       TableWidget(columns: ["Name", "Rough", "Milled", "Parts", ""],
-                  rows: [["Walnut 4/4", "1 1/16 in", "3/4 in", "8", "✓ project stock"],
+                  rows: [["Walnut 4/4", "1 in", "3/4 in", "8", "at the origin, ✓ project stock"],
                          ["Maple 12/4", "3 in", "2 1/4 in square", "4", ""]], selection: [0])
+      HStack { PushButton("Take the board away"); Spacer() }
     } }
-    .padding(.leading, 210).padding(.top, 16).id("E5")
+    .padding(.leading, 8).padding(.top, 8).id("E5")
   }
@@ -46,7 +45,20 @@
   VBoxLayout(spacing: 10) {
-    Text("Walnut 4/4, rough").font(.headline)
+    Text("Walnut 4/4").font(.headline)
+    VStack(alignment: .leading, spacing: 4) {
+      Text("actual 1 in · 6 × 96")
+      Text("Sold as 4/4, really 1 in")
+      Text("Has grain, along its length")
+      HStack(spacing: 8) { Text("Sizes from:"); Link("NHLA rules, Standard Thicknesses", destination: "#"); Callout(8) }
+      Text("Boards come in random widths: measure your board")
+    }
+    .id("E8")
+    HStack(spacing: 6) { PushButton("Use this stock"); Spacer() }
+    HStack(spacing: 8) { PushButton("Set as project stock").disabled().id("E3"); Callout(3); Spacer() }
+    Separator()
     HStack(spacing: 8) { Text("Mill to").bold(); Callout(4) }
     VStack(alignment: .leading, spacing: 6) {
-      HStack(spacing: 8) { RadioButton("Thickness", checked: true).frame(width: 92); LineEdit("3/4").frame(maxWidth: .infinity).state(.focused) }
-      HStack(spacing: 8) { RadioButton("Square").frame(width: 92); LineEdit(placeholderText: "size or parameter").frame(maxWidth: .infinity) }
+      RadioButton("Leave it rough")
+      RadioButton("Thickness", checked: true)
+      RadioButton("Square")
+      LineEdit("3/4", placeholderText: "size or parameter").frame(maxWidth: .infinity).state(.focused)
     }
@@ -57,7 +69,8 @@
       FormLayout {
-        FormRow("Actual thickness:") { LineEdit("1 1/16 in") }
-        FormRow("Width:") { LineEdit("8 in") }
+        FormRow("Actual thickness:") { LineEdit("1 in") }
+        FormRow("Width:") { LineEdit("6 in") }
         FormRow("Length:") { LineEdit("96 in") }
+        FormRow("Keep in:") { ComboBox(items: ["This project only", "My library", "Everyone in the space"], currentText: "This project only") }
       }
-      HStack { Spacer(); PushButton("Reset to library") }
+      HStack(spacing: 6) { PushButton("Save sizes"); PushButton("Reset to library").disabled(); Spacer() }
     }
@@ -65,3 +78,7 @@
     Separator()
-    HStack(spacing: 8) { PushButton("Set as project stock").id("E3"); Callout(3); Spacer() }
+    VStack(alignment: .leading, spacing: 6) {
+      HStack(spacing: 8) { LineEdit(placeholderText: "Name of a new stock").frame(maxWidth: .infinity); Callout(7) }
+      HStack { PushButton("Add as new stock").disabled(); Spacer() }
+    }
+    .id("E7")
     Spacer()
--- a/viewport.svg
+++ b/viewport.svg
@@ -1 +1 @@
-<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="904" height="682" fill="#f7f8fa"/><path d="M153.3 242.4L751.8 588" fill="none" stroke="#e3e7eb"/><path d="M120 261.6L718.6 607.2" fill="none" stroke="#e3e7eb"/><path d="M86.7 280.8L685.3 626.4" fill="none" stroke="#e3e7eb"/><path d="M53.5 300L652.1 645.6" fill="none" stroke="#e3e7eb"/><path d="M20.2 319.2L618.8 664.8" fill="none" stroke="#e3e7eb"/><path d="M-13 338.4L585.6 684" fill="none" stroke="#e3e7eb"/><path d="M-46.3 357.6L552.3 703.2" fill="none" stroke="#e3e7eb"/><path d="M153.3 242.4L-46.3 357.6" fill="none" stroke="#e3e7eb"/><path d="M219.8 280.8L20.2 396" fill="none" stroke="#e3e7eb"/><path d="M286.3 319.2L86.7 434.4" fill="none" stroke="#e3e7eb"/><path d="M352.8 357.6L153.3 472.8" fill="none" stroke="#e3e7eb"/><path d="M419.3 396L219.8 511.2" fill="none" stroke="#e3e7eb"/><path d="M485.8 434.4L286.3 549.6" fill="none" stroke="#e3e7eb"/><path d="M552.3 472.8L352.8 588" fill="none" stroke="#e3e7eb"/><path d="M618.8 511.2L419.3 626.4" fill="none" stroke="#e3e7eb"/><path d="M685.3 549.6L485.8 664.8" fill="none" stroke="#e3e7eb"/><path d="M751.8 588L552.3 703.2" fill="none" stroke="#e3e7eb"/><path d="M120 293.2L652.1 600.4L607.7 626L75.7 318.8z" fill="#c8ac8b" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M75.7 325.6L607.7 632.8L607.7 626L75.7 318.8z" fill="#b89a78" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M652.1 607.2L607.7 632.8L607.7 626L652.1 600.4z" fill="#a5876a" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M116.7 301.5L274.6 395.9L468.1 501.9L636.6 603" fill="none" stroke="#a5876a" stroke-width=".9"/><path d="M108.4 306.3L266.3 400.7L459.7 506.7L628.2 607.8" fill="none" stroke="#a5876a" stroke-width=".9"/><path d="M97.8 312.4L255.8 406.8L449.2 512.7L617.7 613.9" fill="none" stroke="#a5876a" stroke-width=".9"/><path d="M89 317.5L246.9 411.9L440.4 517.9L608.8 619" fill="none" stroke="#a5876a" stroke-width=".9"/><path d="M59.7 353.6L591.7 660.8" fill="none" stroke="#444"/><path d="M56.7 348.6L62.7 358.6" fill="none" stroke="#444"/><path d="M588.7 655.8L594.7 665.8" fill="none" stroke="#444"/><rect x="302.4" y="496.2" width="46.5" height="21" rx="3" fill="#fff" /><text x="325.7" y="511.2" text-anchor="middle" fill="#222" >96 in</text><path d="M666.1 615.2L621.7 640.8" fill="none" stroke="#444"/><path d="M663.1 620.2L669.1 610.2" fill="none" stroke="#444"/><path d="M618.7 645.8L624.7 635.8" fill="none" stroke="#444"/><rect x="652.3" y="638.2" width="39.6" height="21" rx="3" fill="#fff" /><text x="672.1" y="653.2" text-anchor="middle" fill="#222" >8 in</text><circle cx="120" cy="293.2" r="4" fill="#fff" stroke="#444"/><rect x="95.3" y="262.2" width="53.4" height="21" rx="3" fill="#fff" /><text x="122" y="277.2" text-anchor="middle" fill="#222" >Origin</text></svg>
\ No newline at end of file
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="904" height="682" fill="#f7f8fa"/><path d="M153.3 242.4L751.8 588" fill="none" stroke="#e3e7eb"/><path d="M120 261.6L718.6 607.2" fill="none" stroke="#e3e7eb"/><path d="M86.7 280.8L685.3 626.4" fill="none" stroke="#e3e7eb"/><path d="M53.5 300L652.1 645.6" fill="none" stroke="#e3e7eb"/><path d="M20.2 319.2L618.8 664.8" fill="none" stroke="#e3e7eb"/><path d="M-13 338.4L585.6 684" fill="none" stroke="#e3e7eb"/><path d="M-46.3 357.6L552.3 703.2" fill="none" stroke="#e3e7eb"/><path d="M153.3 242.4L-46.3 357.6" fill="none" stroke="#e3e7eb"/><path d="M219.8 280.8L20.2 396" fill="none" stroke="#e3e7eb"/><path d="M286.3 319.2L86.7 434.4" fill="none" stroke="#e3e7eb"/><path d="M352.8 357.6L153.3 472.8" fill="none" stroke="#e3e7eb"/><path d="M419.3 396L219.8 511.2" fill="none" stroke="#e3e7eb"/><path d="M485.8 434.4L286.3 549.6" fill="none" stroke="#e3e7eb"/><path d="M552.3 472.8L352.8 588" fill="none" stroke="#e3e7eb"/><path d="M618.8 511.2L419.3 626.4" fill="none" stroke="#e3e7eb"/><path d="M685.3 549.6L485.8 664.8" fill="none" stroke="#e3e7eb"/><path d="M751.8 588L552.3 703.2" fill="none" stroke="#e3e7eb"/><path d="M120 293.2L652.1 600.4L607.7 626L75.7 318.8z" fill="#c8ac8b" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M75.7 325.6L607.7 632.8L607.7 626L75.7 318.8z" fill="#b89a78" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M652.1 607.2L607.7 632.8L607.7 626L652.1 600.4z" fill="#a5876a" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M116.7 301.5L274.6 395.9L468.1 501.9L636.6 603" fill="none" stroke="#a5876a" stroke-width=".9"/><path d="M108.4 306.3L266.3 400.7L459.7 506.7L628.2 607.8" fill="none" stroke="#a5876a" stroke-width=".9"/><path d="M97.8 312.4L255.8 406.8L449.2 512.7L617.7 613.9" fill="none" stroke="#a5876a" stroke-width=".9"/><path d="M89 317.5L246.9 411.9L440.4 517.9L608.8 619" fill="none" stroke="#a5876a" stroke-width=".9"/><path d="M59.7 353.6L591.7 660.8" fill="none" stroke="#444"/><path d="M56.7 348.6L62.7 358.6" fill="none" stroke="#444"/><path d="M588.7 655.8L594.7 665.8" fill="none" stroke="#444"/><rect x="302.4" y="496.2" width="46.5" height="21" rx="3" fill="#fff" /><text x="325.7" y="511.2" text-anchor="middle" fill="#222" >96 in</text><path d="M666.1 615.2L621.7 640.8" fill="none" stroke="#444"/><path d="M663.1 620.2L669.1 610.2" fill="none" stroke="#444"/><path d="M618.7 645.8L624.7 635.8" fill="none" stroke="#444"/><rect x="652.3" y="638.2" width="39.6" height="21" rx="3" fill="#fff" /><text x="672.1" y="653.2" text-anchor="middle" fill="#222" >6 in</text><circle cx="120" cy="293.2" r="4" fill="#fff" stroke="#444"/><rect x="95.3" y="262.2" width="53.4" height="21" rx="3" fill="#fff" /><text x="122" y="277.2" text-anchor="middle" fill="#222" >Origin</text></svg>
\ No newline at end of file
```
