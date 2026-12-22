---
id: SCR-SKETCH-06.CR-3
target: SCR-SKETCH-06
kind: correction
version: 0.16.9
date: 2026-12-21
issue: "#61"
summary: "as built (#61): cards are list rows without hover enlarging or dragging; Use here sits under the list, Linked grey until linked copies are built; the placement handles are an Anchor list, Rotate 90°, Mirror and OK in the hint row, A takes the next anchor; Tags… gives tags; no search box entry; mockup and canvas as built"
pins: [definition@0.11.1]
from: fefb5b8eeff1
to: 6214a7eea4fe
---

## Clauses

@ E3 edit
~ Sketch card | a [-thumbnail,-]{+thumbnail (the sketch seen straight on, drawn at 160 × 110 and shown at half that size),+} the name, the part and "Used 3 [-times"-]{+times", "Used once" or "Not used"+} | [-hover-]{+a+} [-enlarges-]{+row+} [-the thumbnail; drag onto-]{+of+} a [-face-]{+list;+} [-or-]{+a+} [-the-]{+click+} [-canvas to use-]{+selects+} it
@ E5 edit
~ Choices with no sketch open | Use here ▸ Copy, Use here ▸ Linked | [-on-]{+under+} the {+list while a card is +}selected [-card;-]{+and+} [-then-]{+no+} [-pick-]{+sketch is open; Linked is grey with the hover text "Linked copies are not built yet"; Copy asks for+} a face [-and-]{+in+} [-an-]{+the+} [-anchor-]{+hint row, then places the copy as E6 says+}
@ E6 replace
- Placement handles | drag, a Rotate 90° button, a Mirror button, OK | on the sketch being placed
+ Placement handles | the list Anchor (Centre of the outline, Centre of circle n, Point n, Origin), a Rotate 90° button, a Mirror button, OK | in the hint row while the copy is placed; the ghost follows the pointer by its anchor and snaps to the face's edges, their ends, its centre and its origin
@ I1 replace
- entry: the Sketches tab, or the search box
+ entry: the Sketches tab; Tags… in a sketch's right-click menu (SCR-MODEL-01.E2) gives it tags, separated by commas, which E2 offers
@ I3 replace
- during placement R rotates by 90°, M mirrors, Enter accepts and Esc cancels
+ during placement R rotates by 90°, M mirrors, A takes the next anchor, a click or Enter accepts and Esc cancels; the hint row reads "Click or Enter places it · R turns, M mirrors, A next anchor · Esc ends it"

## Files

```diff
--- a/canvas.svg
+++ b/canvas.svg
@@ -1 +1 @@
-<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="904" height="682" fill="#f7f8fa"/><path d="M165.8 170h572.4a31.799999999999997 31.799999999999997 0 0 1 31.799999999999997 31.799999999999997v166.95a79.5 79.5 0 0 1 -79.5 79.5h-477.0a79.5 79.5 0 0 1 -79.5 -79.5v-166.95a31.799999999999997 31.799999999999997 0 0 1 31.799999999999997 -31.799999999999997z" stroke="#6b7278" stroke-width="1.4" fill="#9cc3ee" stroke-linejoin="round"/><path d="M319.5 217.7h265.0v164.29999999999998h-265.0z" stroke="#6b7278" stroke-width="1.3" fill="#f7f8fa" stroke-linejoin="round"/><path d="M205.55 238.9h42.4v42.4h42.4v42.4h-42.4v42.4h-42.4v-42.4h-42.4v-42.4h42.4z" stroke="#6b7278" stroke-width="1.3" fill="#f7f8fa" stroke-linejoin="round"/><circle cx="676" cy="261" r="17" stroke="#1f6fd0" stroke-width="2" fill="#8db9ec" stroke-dasharray="6 3"/><circle cx="718" cy="303" r="17" stroke="#1f6fd0" stroke-width="2" fill="#8db9ec" stroke-dasharray="6 3"/><circle cx="676" cy="345" r="17" stroke="#1f6fd0" stroke-width="2" fill="#8db9ec" stroke-dasharray="6 3"/><circle cx="634" cy="303" r="17" stroke="#1f6fd0" stroke-width="2" fill="#8db9ec" stroke-dasharray="6 3"/><path d="M602 229h148v148h-148z" stroke="#1f6fd0" stroke-width="1.6" fill="none" stroke-linejoin="round" stroke-dasharray="6 3"/><circle cx="602" cy="229" r="4.5" stroke="#1f6fd0" stroke-width="1.8" fill="#fff"/><circle cx="750" cy="229" r="4.5" stroke="#1f6fd0" stroke-width="1.8" fill="#fff"/><circle cx="602" cy="377" r="4.5" stroke="#1f6fd0" stroke-width="1.8" fill="#fff"/><circle cx="750" cy="377" r="4.5" stroke="#1f6fd0" stroke-width="1.8" fill="#fff"/><path d="M660 303h32M676 287v32" stroke="#1f6fd0" stroke-width="2.5" fill="none" stroke-linejoin="round"/><path d="M652 303L661.0 306.6L661.0 299.4z" fill="#1f6fd0"/><path d="M700 303L691.0 299.4L691.0 306.6z" fill="#1f6fd0"/><path d="M676 279L679.6 288.0L672.4 288.0z" fill="#1f6fd0"/><path d="M676 327L672.4 318.0L679.6 318.0z" fill="#1f6fd0"/><rect x="616.0" y="195" width="120.0" height="22" rx="11" fill="#eef5ff" stroke="#1f6fd0" stroke-dasharray="4 2"/><text x="676" y="210.5" text-anchor="middle" fill="#1f6fd0" font-size="13">Button grid 2×2</text></svg>
\ No newline at end of file
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="904" height="682" fill="#f7f8fa"/><path d="M165.8 170h572.4a31.799999999999997 31.799999999999997 0 0 1 31.799999999999997 31.799999999999997v166.95a79.5 79.5 0 0 1 -79.5 79.5h-477.0a79.5 79.5 0 0 1 -79.5 -79.5v-166.95a31.799999999999997 31.799999999999997 0 0 1 31.799999999999997 -31.799999999999997z" stroke="#6b7278" stroke-width="1.4" fill="#9cc3ee" stroke-linejoin="round"/><path d="M319.5 217.7h265.0v164.29999999999998h-265.0z" stroke="#6b7278" stroke-width="1.3" fill="#f7f8fa" stroke-linejoin="round"/><path d="M205.55 238.9h42.4v42.4h42.4v42.4h-42.4v42.4h-42.4v-42.4h-42.4v-42.4h42.4z" stroke="#6b7278" stroke-width="1.3" fill="#f7f8fa" stroke-linejoin="round"/><circle cx="676" cy="261" r="17" stroke="#1f6fd0" stroke-width="2" fill="#8db9ec" stroke-dasharray="6 3"/><circle cx="718" cy="303" r="17" stroke="#1f6fd0" stroke-width="2" fill="#8db9ec" stroke-dasharray="6 3"/><circle cx="676" cy="345" r="17" stroke="#1f6fd0" stroke-width="2" fill="#8db9ec" stroke-dasharray="6 3"/><circle cx="634" cy="303" r="17" stroke="#1f6fd0" stroke-width="2" fill="#8db9ec" stroke-dasharray="6 3"/><rect x="616.0" y="195" width="120.0" height="22" rx="11" fill="#eef5ff" stroke="#1f6fd0" stroke-dasharray="4 2"/><text x="676" y="210.5" text-anchor="middle" fill="#1f6fd0" font-size="13">Button grid 2×2</text></svg>
\ No newline at end of file
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -21,5 +21,3 @@
         }
-        SketchCard(picture: "SCR-SKETCH-06/grid.svg", name: "Button grid 2×2", part: "Main board", used: "Used 2 times", selected: true) {
-          HStack(spacing: 4) { VStack(spacing: 4) { PushButton("Use here ▸ Copy").frame(width: 130); PushButton("Use here ▸ Linked", checked: true).frame(width: 130) }.id("E5"); Callout(5); Spacer() }
-        }
+        SketchCard(picture: "SCR-SKETCH-06/grid.svg", name: "Button grid 2×2", part: "Main board", used: "Used 2 times", selected: true)
         HStack(spacing: 4) { SketchCard(picture: "SCR-SKETCH-06/openings.svg", name: "Case openings", part: "Case", used: "Used 3 times").id("E3"); Callout(3) }
@@ -28,2 +26,3 @@
         Spacer()
+        HStack(spacing: 4) { VStack(spacing: 4) { PushButton("Use here ▸ Copy").frame(width: 130); PushButton("Use here ▸ Linked").frame(width: 130).disabled() }.id("E5"); Callout(5); Spacer() }
       }
@@ -36,8 +35,2 @@
   CanvasStage(picture: "SCR-SKETCH-06/canvas.svg") {
-    HStack(spacing: 6) {
-      HStack(spacing: 4) { PushButton("Rotate 90°"); PushButton("Mirror"); PushButton("OK", default: true) }.padding(5).background(.surface).border(.separator).cornerRadius(3)
-      Callout(6)
-    }
-    .position(x: 690, y: 412)
-    Area(width: 240, height: 250).position(x: 690, y: 305).id("E6")
     OtherState(caption: "The selected card with a sketch open", width: 250) {
@@ -50,3 +43,5 @@
 } hint: {
-  Label("")
+  Label("Click or Enter places it · R turns, M mirrors, A next anchor · Esc ends it")
+  HStack(spacing: 4) { Label("Anchor"); ComboBox(items: ["Centre of the outline"], currentText: "Centre of the outline"); PushButton("Rotate 90°"); PushButton("Mirror"); PushButton("OK", default: true) }.id("E6")
+  Callout(6)
 } right: {
```
