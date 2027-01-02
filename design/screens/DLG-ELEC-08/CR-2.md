---
id: DLG-ELEC-08.CR-2
target: DLG-ELEC-08
kind: revision
version: pending
date: 2027-01-01
issue: 124
summary: "As built (#124): names of the readings, Next, and what Save does"
pins: [definition@0.12.4]
from: 77353058a034
to: e8f8a16d9f4f
---

## Clauses

@ E2 edit
~ Step fields | [-module-]{+"Display+} [-width,-]{+width",+} [-module-]{+"Display+} [-height,-]{+height",+} [-thickness,-]{+"Thickness",+} [-picture-]{+"Picture+} [-width,-]{+width",+} [-picture-]{+"Picture+} [-height,-]{+height",+} [-distance from the module's left-]{+"Left+} edge to [-the-]{+picture",+} [-picture, distance from its top-]{+"Top+} edge to [-the picture-]{+picture"+} | one field per step with a [-one-line -]hint on how to hold the [-callipers-]{+callipers; the readings already taken stand above it with a tick and change with a click+}
@ E3 edit
~ Offset | worked out from the [-steps-]{+steps; before the last one it says that it will be there then+} | "The picture is 2.1 mm right of centre and 1.4 mm above it."
@ E4 edit
~ Name | "My display" | [-saved-]{+the name+} in the member's own [-library-]{+library; a name that is taken is refused+}
@ S1 edit
~ state picture larger than the [-module:-]{+display:+} → "The picture can't be wider than the [-module-]{+display+} (121 mm)."
@ S2 edit
~ state picture outside the [-module:-]{+display:+} → "These numbers put the picture 3 mm past the right edge."
@ I1 edit
~ entry: Measure my display on the Boards shelf, or in [-the -]Cutout[- tool-] when [-the-]{+it+} [-display-]{+is+} [-has-]{+set+} [-no-]{+to+} [-picture data-]{+Displays+}
@ I2 edit
~ Enter{+ or Next+} moves to the next measurement; Back returns
@ I3 replace
- exit: Save adds the display to the library and places it
+ exit: Save, which is there after the seventh measurement, adds the display to My library and to the open project; Cancel or Esc changes nothing

## Files

```diff
--- a/display.svg
+++ b/display.svg
@@ -1 +1 @@
-<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 520 300" width="520" height="300" font-family="Helvetica,Arial,sans-serif" font-size="12"><rect width="520" height="300" fill="#f7f8fa"/><rect x="72" y="40" width="375.1" height="235.6" fill="#2f6f4f" stroke="#1d4a34" stroke-width="1.4" rx="4" /><circle cx="81.3" cy="49.3" r="4.65" fill="#fff" stroke="#6b7278" stroke-width="1" /><circle cx="81.3" cy="266.3" r="4.65" fill="#fff" stroke="#6b7278" stroke-width="1" /><circle cx="437.8" cy="49.3" r="4.65" fill="#fff" stroke="#6b7278" stroke-width="1" /><circle cx="437.8" cy="266.3" r="4.65" fill="#fff" stroke="#6b7278" stroke-width="1" /><rect x="98.66" y="53.02" width="334.8" height="200.88" fill="#1a2129" stroke="#111" stroke-width="1.3" /><text x="266.06" y="154.7" text-anchor="middle" fill="#fff" >Picture</text><path d="M165 22L165 40" stroke="#1f6fd0" stroke-width="2.4" fill="none" /><path d="M165 53.02L165 73.02" stroke="#1f6fd0" stroke-width="2.4" fill="none" /><path d="M160.0 32.0L170.0 32.0L165.0 40.0z" fill="#1f6fd0" stroke="#1f6fd0" stroke-width="1.3" stroke-linejoin="round" /><path d="M160.0 61.0L170.0 61.0L165.0 53.0z" fill="#1f6fd0" stroke="#1f6fd0" stroke-width="1.3" stroke-linejoin="round" /><path d="M152.6 40L177.4 40" stroke="#1f6fd0" stroke-width="2.4" fill="none" /><path d="M152.6 53.02L177.4 53.02" stroke="#1f6fd0" stroke-width="2.4" fill="none" /><rect x="139.92" y="2.6" width="50.16" height="19.2" fill="#fff" stroke="#1f6fd0" stroke-width="1.2" rx="3" /><text x="165" y="16.4" text-anchor="middle" fill="#1f6fd0" font-size="12" >4.2 mm</text><rect x="196.31" y="282.2" width="126.48" height="19.2" fill="#fff" stroke="none" stroke-width="1.2" rx="3" /><text x="259.55" y="296" text-anchor="middle" fill="#222" font-size="12" >Module 121 × 76 mm</text></svg>
\ No newline at end of file
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 520 300" width="520" height="300" font-family="Helvetica,Arial,sans-serif" font-size="12"><rect width="520" height="300" fill="#f7f8fa"/><rect x="72" y="40" width="375.1" height="235.6" fill="#2f6f4f" stroke="#1d4a34" stroke-width="1.4" rx="4" /><circle cx="81.3" cy="49.3" r="4.65" fill="#fff" stroke="#6b7278" stroke-width="1" /><circle cx="81.3" cy="266.3" r="4.65" fill="#fff" stroke="#6b7278" stroke-width="1" /><circle cx="437.8" cy="49.3" r="4.65" fill="#fff" stroke="#6b7278" stroke-width="1" /><circle cx="437.8" cy="266.3" r="4.65" fill="#fff" stroke="#6b7278" stroke-width="1" /><rect x="98.66" y="53.02" width="334.8" height="200.88" fill="#1a2129" stroke="#111" stroke-width="1.3" /><text x="266.06" y="154.7" text-anchor="middle" fill="#fff" >Picture</text><path d="M165 22L165 40" stroke="#1f6fd0" stroke-width="2.4" fill="none" /><path d="M165 53.02L165 73.02" stroke="#1f6fd0" stroke-width="2.4" fill="none" /><path d="M160.0 32.0L170.0 32.0L165.0 40.0z" fill="#1f6fd0" stroke="#1f6fd0" stroke-width="1.3" stroke-linejoin="round" /><path d="M160.0 61.0L170.0 61.0L165.0 53.0z" fill="#1f6fd0" stroke="#1f6fd0" stroke-width="1.3" stroke-linejoin="round" /><path d="M152.6 40L177.4 40" stroke="#1f6fd0" stroke-width="2.4" fill="none" /><path d="M152.6 53.02L177.4 53.02" stroke="#1f6fd0" stroke-width="2.4" fill="none" /><rect x="139.92" y="2.6" width="50.16" height="19.2" fill="#fff" stroke="#1f6fd0" stroke-width="1.2" rx="3" /><text x="165" y="16.4" text-anchor="middle" fill="#1f6fd0" font-size="12" >4.2 mm</text><rect x="196.31" y="282.2" width="126.48" height="19.2" fill="#fff" stroke="none" stroke-width="1.2" rx="3" /><text x="259.55" y="296" text-anchor="middle" fill="#222" font-size="12" >Display 121 × 76 mm</text></svg>
\ No newline at end of file
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -22,10 +22,10 @@
       VStack(alignment: .leading, spacing: 8) {
-        Reading(label: "Module width", value: "121 mm")
-        Reading(label: "Module height", value: "76 mm")
-        Reading(label: "Thickness", value: "6.5 mm")
+        Reading(label: "Display width", value: "121 mm")
+        Reading(label: "Display height", value: "76 mm")
+        Reading(label: "Thickness", value: "3.1 mm")
         Reading(label: "Picture width", value: "108 mm")
         Reading(label: "Picture height", value: "64.8 mm")
-        Reading(label: "Module's left edge to the picture", value: "8.6 mm")
+        Reading(label: "Left edge to picture", value: "8.6 mm")
         Divider()
-        Text("Module's top edge to the picture").bold()
+        Text("Top edge to picture").bold()
         LineEdit("4.2 mm").state(.focused)
@@ -37,3 +37,3 @@
   }
-  HStack(spacing: 8) { Text("The picture is 2.1 mm right of centre and 1.4 mm above it.").bold().id("E3"); Callout(3); Spacer() }
+  HStack(spacing: 8) { Text("After the last measurement: The picture is 2.1 mm right of centre and 1.4 mm above it.").id("E3"); Callout(3); Spacer() }
   Separator()
@@ -42,3 +42,3 @@
     Spacer()
-    PushButton("Cancel"); PushButton("Back"); PushButton("Save", default: true)
+    PushButton("Cancel"); PushButton("Back"); PushButton("Next", default: true); PushButton("Save").disabled()
   }
--- a/prose.md
+++ b/prose.md
@@ -1 +1 @@
-This guide asks for seven calliper readings, one at a time, and saves the display as a library part whose picture area is known.
+This guide asks for seven calliper readings, one at a time, and saves the display as a library part whose picture area is known. The picture is what lights up, not the dark frame around it; the hints say so, because mixing the two up moves the window.
```
