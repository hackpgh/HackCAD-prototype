---
id: SCR-MODEL-10.CR-2
target: SCR-MODEL-10
kind: correction
version: 0.15.7
date: 2026-12-20
issue: "#44"
summary: "as built (#44): one Split tool whose panel makes a split, a two-part enclosure or a lip (I1); Join with is one choice in the panel (E3); the clearance is the printer's slip fit unless a value is set (E5); the enclosure and the lip tool choose the half with the lip, Back half or Front half, and the lip tool the split (E8, E9); a plane that misses and pins without room turn the ghost red and the panel names the cause (S1, S2); the mockup shows the panel as built"
pins: [definition@0.10.1]
from: 64c6b269e67e
to: 90ab53bbc0b2
---

## Clauses

@ E3 edit
~ Join with | None, Alignment pins, Dovetails, Screw bosses | {+one of them is chosen in the panel (the core takes +}pins and bosses [-can be used together.-]{+together).+}
@ E5 edit
~ Clearance | {+value, or "Slip +}fit [-name-]{+of+} [-and-]{+the+} [-value-]{+printer"+} | from the [-printer.-]{+printer unless a value is set.+}
@ E8 edit
~ Enclosure: Lip |[- Lip and groove with Clearance;-] which half carries the [-lip-]{+lip, Back half or Front half, with Clearance+} | Two-part enclosure [-only.-]{+only; the other half gets the groove.+}
@ E9 edit
~ Lip tool | [-Body-]{+the+} [-with-]{+split, its wall, which half carries the+} lip,[- Body with groove,-] Clearance | for two bodies that are already [-split.-]{+split; the other half gets the groove.+}
@ S1 edit
~ the plane misses the body: {+the ghost is +}red [-plane,-]{+and the panel says+} "The plane does not cross this body".
@ S2 edit
~ no room for pins: the [-pins-]{+ghost+} [-concerned-]{+is+} [-are-]{+red+} [-red,-]{+and the panel names each pin or boss concerned,+} "Not enough material for [-this-]{+pin 1 and+} pin [-·-]{+2.+} Move [-it-]{+them, use smaller pins+} or [-use-]{+screws,+} [-a-]{+or+} [-smaller one".-]{+fewer."+}
@ I1 replace
- entry: Split, Lip or Two-part enclosure on the toolbar.
+ entry: Split on the toolbar; its panel offers Split a body, Two-part enclosure or Lip on a split.

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -20,2 +20,5 @@
       FormLayout {
+        FormRow("Make:") { ComboBox(items: ["Split a body", "Two-part enclosure", "Lip on a split"], currentText: "Split a body") }
+      }
+      FormLayout {
         FormRow("Bodies:") { LineEdit("Outer + liner, both"); Callout(1) }.id("E1")
@@ -30,16 +33,7 @@
       }
-      VStack(alignment: .leading, spacing: 5) {
-        HStack(spacing: 6) { Text("Join with:"); Callout(3) }
-        CheckBox("None"); CheckBox("Alignment pins", checked: true); CheckBox("Dovetails"); CheckBox("Screw bosses", checked: true)
+      FormLayout {
+        FormRow("Join with:") { ComboBox(items: ["None", "Alignment pins", "Dovetails", "Screw bosses"], currentText: "Alignment pins"); Callout(3) }.id("E3")
+        FormRow("How many:") { SpinBox(value: 3).frame(width: 60); Callout(4) }.id("E4")
+        FormRow("Clearance:") { LineEdit("Slip fit of the printer"); Callout(5) }.id("E5")
       }
-      .id("E3")
-      HStack(spacing: 6) {
-        FormLayout {
-          FormRow("Pins:") { SpinBox(value: 3).frame(width: 60); LineEdit("Ø3 mm") }
-          FormRow("Bosses:") { SpinBox(value: 2).frame(width: 60); ComboBox(items: ["M2", "M3"], currentText: "M2") }
-        }
-        .id("E4")
-        Callout(4)
-      }
-      FormLayout { FormRow("Clearance:") { ComboBox(items: ["Slip · 0.2 mm"], currentText: "Slip · 0.2 mm"); Callout(5) }.id("E5") }
       Spacer()
@@ -60,3 +54,3 @@
           FormRow("Wall:") { LineEdit("2 mm"); Callout(6) }.id("E6")
-          FormRow("Split at:") { LineEdit("11 mm"); Callout(7) }.id("E7")
+          FormRow("Split at height:") { LineEdit("11 mm"); Callout(7) }.id("E7")
         }
@@ -64,5 +58,4 @@
           FormLayout {
-            FormRow("Lip:") { ComboBox(items: ["Lip and groove"], currentText: "Lip and groove") }
+            FormRow("Lip on:") { ComboBox(items: ["Back half", "Front half"], currentText: "Back half") }
             FormRow("Clearance:") { LineEdit("0.2 mm") }
-            FormRow("Lip on:") { ComboBox(items: ["Back shell", "Front shell"], currentText: "Back shell") }
           }
@@ -83,4 +76,5 @@
           FormLayout {
-            FormRow("Body with lip:") { LineEdit("Back shell") }
-            FormRow("Body with groove:") { LineEdit("Front shell") }
+            FormRow("Split:") { ComboBox(items: ["Split 1"], currentText: "Split 1") }
+            FormRow("Wall:") { LineEdit("2 mm") }
+            FormRow("Lip on:") { ComboBox(items: ["Back half", "Front half"], currentText: "Back half") }
             FormRow("Clearance:") { LineEdit("0.2 mm") }
```
