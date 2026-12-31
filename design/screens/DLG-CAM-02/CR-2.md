---
id: DLG-CAM-02.CR-2
target: DLG-CAM-02
kind: revision
version: pending
date: 2026-12-31
issue: 94
summary: "as built (#94): the panel with its pin rows, the longest pin, Replay in the panel and the margin that the pins need"
pins: [definition@0.12.4]
from: d9387ca8966b
to: c5ee36acb2b1
---

## Clauses

@ E1 edit
~ Flip | - | On X axis, On Y axis, or Same side [-up-]{+up, each with the edge that goes over on hover+}
@ E2 replace
- Flip animation | stock and axis | The blank turns over in the viewport with front and back marked; Replay repeats it
+ Flip animation | stock and axis | The blank turns over in the viewport in 1.5 s, with its front edge marked and named and for a turn on the Y axis its left edge as well; the two pins stand still, and the part is drawn faintly as the model has it and does not turn; Replay in the panel repeats it
@ E3 edit
~ Registration pins | job | Pin diameter (1/4 in), and two pins placed in the margin on the flip axis; [-they-]{+for+} [-drag-]{+each+} [-only-]{+its distance from the edge of the blank+} along the [-axis-]{+axis, which is typed+}
@ E4 edit
~ Pin check | both setups | "Pin holes line [-up"-]{+up+} [-with a check mark,-]{+✓",+} or "Pin 1 lands 1.0 in from its hole" with Put pins on the [-axis-]{+axis; below it a pin that stands in the part and how long the pins may be, so that the bit passes over them+}
@ E5 edit
~ Flip wording | axis | "Turn the blank over so that the front edge goes to the [-back",-]{+back." or "Turn the blank over so that the left edge goes to the right.",+} also[- printed-] on the setup sheet
@ E6 edit
~ Add setup button | - | [-Creates-]{+Add setup, or Save when an existing setup is changed; creates+} the setup, adds the pin holes first in the first setup and the outline last in the last
@ S1 edit
~ state no room: the margin is too small for the pins → "The margin must be at least [-12.4-]{+0.487+} [-mm-]{+in+} for these [-pins"-]{+pins."+} with Use this {+margin, which a blank with a +}margin{+ has; for any other blank the line asks for a larger one+}
@ I1 edit
~ entry: Add setup in the [-toolbar;-]{+toolbar, or Change setup… in the right-click menu of a setup;+} Escape cancels
@ A1 edit
~ With reduced motion on, the animation is replaced by three still [-pictures:-]{+pictures in the panel:+} before, half way and [-after-]{+after; in the view the blank stays as it lies before the turn+}

## Files

```diff
--- a/flip.svg
+++ b/flip.svg
@@ -1 +1 @@
-<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="904" height="682" fill="#f7f8fa"/><path d="M85.8 304.2L467.7 524.8L740.5 367.2L358.6 146.8z" fill="#8db9ec" stroke="#1f6fd0" stroke-width="1.4" stroke-linejoin="round" fill-opacity=".14" stroke-dasharray="7 4"/><path d="M85.8 320L467.7 540.5L467.7 524.8L85.8 304.2z" fill="none" stroke="#1f6fd0" stroke-width="1.1" stroke-linejoin="round" stroke-dasharray="7 4"/><path d="M467.7 540.5L740.5 383L740.5 367.2L467.7 524.8z" fill="none" stroke="#1f6fd0" stroke-width="1.1" stroke-linejoin="round" stroke-dasharray="7 4"/><path d="M173.1 205L222.2 233.4" fill="none" stroke="#1f6fd0" stroke-width="1.6" stroke-linejoin="round"/><path d="M526.1 369.6L670.6 553.2L682.2 538.2L537.6 354.5z" fill="#b3a482" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M144.1 149.1L526.1 369.6L537.6 354.5L155.7 134z" fill="#c3b597" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M144.1 149.1L526.1 369.6L670.6 553.2L288.7 332.7z" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M158.1 160.4L521.8 370.4L656.7 541.9L293 331.9z" fill="none" stroke="#6b7278" stroke-width="0.8" stroke-linejoin="round" stroke-dasharray="4 3"/><path d="M461.4 375.6L466.3 382.5L469.1 388.1L469.7 392.1L468.2 394.6L464.5 395.3L458.8 394.4L451.2 391.7L442 387.5L431.5 381.7L419.9 374.7L407.7 366.6L395.1 357.6L382.7 348.1L370.7 338.3L359.5 328.5L349.5 319L340.9 310.1L334.1 302.1L329.2 295.3L326.4 289.7L325.8 285.6L327.3 283.2L331 282.4L336.7 283.4L344.3 286.1L353.5 290.3L364 296L375.6 303.1L387.8 311.2L400.4 320.2L412.8 329.7L424.8 339.5L436 349.3L446 358.8L454.6 367.6z" fill="#b9aa88" stroke="#6b7278" stroke-width="1.1" stroke-linejoin="round" /><path d="M411.4 346.8L412.9 349.2L413 350.7L411.6 351L408.8 350.1L405 348.1L400.4 345.2L395.6 341.7L391 337.9L387 334.2L384.1 331L382.5 328.6L382.5 327.1L383.9 326.8L386.7 327.7L390.5 329.7L395.1 332.6L399.9 336.1L404.5 339.9L408.5 343.5z" fill="#3d4650" stroke="#6b7278" stroke-width="1" stroke-linejoin="round" /><path d="M196.7 182.7L331.6 354.2" fill="none" stroke="#6b7278" stroke-width="1" stroke-linejoin="round" stroke-dasharray="5 4"/><path d="M210.3 190.6L345.3 362" fill="none" stroke="#6b7278" stroke-width="1" stroke-linejoin="round" stroke-dasharray="5 4"/><path d="M469.5 340.2L604.4 511.7" fill="none" stroke="#6b7278" stroke-width="1" stroke-linejoin="round" stroke-dasharray="5 4"/><path d="M483.1 348.1L618.1 519.5" fill="none" stroke="#6b7278" stroke-width="1" stroke-linejoin="round" stroke-dasharray="5 4"/><path d="M604.1 453.9L656.9 484.3" fill="none" stroke="#1f6fd0" stroke-width="1.6" stroke-linejoin="round"/><path d="M222.2 233.4L604.1 453.9" fill="none" stroke="#1f6fd0" stroke-width="1.4" stroke-linejoin="round" stroke-dasharray="12 4 2 4"/><circle cx="221" cy="243.5" r="6.5" fill="#8db9ec" stroke="#1f6fd0" stroke-width="2.2"/><circle cx="593.8" cy="458.8" r="6.5" fill="#8db9ec" stroke="#1f6fd0" stroke-width="2.2"/><path d="M492.2 538.8L494.5 520L498.5 500.7L503.9 481.2L510.9 461.5L519.1 442L528.7 422.8L539.5 404.1L551.3 386.2L564.1 369.3L577.7 353.5L591.9 339L606.6 325.9L621.6 314.5L636.8 304.8L652.1 296.9L667.1 291L681.8 287L696 285.1L709.6 285.3L722.4 287.5L734.2 291.7L745 297.9L754.6 306.1L762.8 316L769.8 327.7L775.2 341L779.2 355.7" fill="none" stroke="#1f6fd0" stroke-width="3" stroke-linejoin="round"/><path d="M775.2 341L779.2 355.7" stroke="#1f6fd0" stroke-width="3"/><path d="M779.2 355.7L781 345.9L772.6 348.1z" fill="#1f6fd0"/><rect x="218.2" y="177.8" width="52" height="22" rx="3" fill="#fff" stroke="#9aa1a8"/><text x="244.2" y="193.3" text-anchor="middle" fill="#222" font-weight="700">Front</text><rect x="400.1" y="420.5" width="50" height="22" rx="3" fill="#fff" stroke="#9aa1a8"/><text x="425.1" y="436" text-anchor="middle" fill="#222" font-weight="700">Back</text><rect x="625.9" y="493.3" width="70" height="22" rx="3" fill="#fff" stroke="none"/><text x="660.9" y="508.8" text-anchor="middle" fill="#222">Flip axis</text><g><circle cx="196.8" cy="260" r="13" fill="#e8590c" stroke="#fff" stroke-width="2"/><text x="196.8" y="264.6" text-anchor="middle" fill="#fff" font-size="13" font-weight="700">3</text></g><rect x="197.8" y="279" width="46" height="22" rx="3" fill="#fff" stroke="none"/><text x="220.8" y="294.5" text-anchor="middle" fill="#222">Pin 1</text><rect x="538.6" y="444.2" width="46" height="22" rx="3" fill="#fff" stroke="none"/><text x="561.6" y="459.8" text-anchor="middle" fill="#222">Pin 2</text><g><circle cx="654.8" cy="328.8" r="13" fill="#e8590c" stroke="#fff" stroke-width="2"/><text x="654.8" y="333.4" text-anchor="middle" fill="#fff" font-size="13" font-weight="700">2</text></g></svg>
\ No newline at end of file
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="904" height="682" fill="#f7f8fa"/><path d="M85.8 304.2L467.7 524.8L740.5 367.2L358.6 146.8z" fill="#8db9ec" stroke="#1f6fd0" stroke-width="1.4" stroke-linejoin="round" fill-opacity=".14" stroke-dasharray="7 4"/><path d="M85.8 320L467.7 540.5L467.7 524.8L85.8 304.2z" fill="none" stroke="#1f6fd0" stroke-width="1.1" stroke-linejoin="round" stroke-dasharray="7 4"/><path d="M467.7 540.5L740.5 383L740.5 367.2L467.7 524.8z" fill="none" stroke="#1f6fd0" stroke-width="1.1" stroke-linejoin="round" stroke-dasharray="7 4"/><path d="M173.1 205L222.2 233.4" fill="none" stroke="#1f6fd0" stroke-width="1.6" stroke-linejoin="round"/><path d="M526.1 369.6L670.6 553.2L682.2 538.2L537.6 354.5z" fill="#b3a482" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M144.1 149.1L526.1 369.6L537.6 354.5L155.7 134z" fill="#c3b597" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M144.1 149.1L526.1 369.6L670.6 553.2L288.7 332.7z" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M158.1 160.4L521.8 370.4L656.7 541.9L293 331.9z" fill="none" stroke="#6b7278" stroke-width="0.8" stroke-linejoin="round" stroke-dasharray="4 3"/><path d="M461.4 375.6L466.3 382.5L469.1 388.1L469.7 392.1L468.2 394.6L464.5 395.3L458.8 394.4L451.2 391.7L442 387.5L431.5 381.7L419.9 374.7L407.7 366.6L395.1 357.6L382.7 348.1L370.7 338.3L359.5 328.5L349.5 319L340.9 310.1L334.1 302.1L329.2 295.3L326.4 289.7L325.8 285.6L327.3 283.2L331 282.4L336.7 283.4L344.3 286.1L353.5 290.3L364 296L375.6 303.1L387.8 311.2L400.4 320.2L412.8 329.7L424.8 339.5L436 349.3L446 358.8L454.6 367.6z" fill="#b9aa88" stroke="#6b7278" stroke-width="1.1" stroke-linejoin="round" /><path d="M411.4 346.8L412.9 349.2L413 350.7L411.6 351L408.8 350.1L405 348.1L400.4 345.2L395.6 341.7L391 337.9L387 334.2L384.1 331L382.5 328.6L382.5 327.1L383.9 326.8L386.7 327.7L390.5 329.7L395.1 332.6L399.9 336.1L404.5 339.9L408.5 343.5z" fill="#3d4650" stroke="#6b7278" stroke-width="1" stroke-linejoin="round" /><path d="M196.7 182.7L331.6 354.2" fill="none" stroke="#6b7278" stroke-width="1" stroke-linejoin="round" stroke-dasharray="5 4"/><path d="M210.3 190.6L345.3 362" fill="none" stroke="#6b7278" stroke-width="1" stroke-linejoin="round" stroke-dasharray="5 4"/><path d="M469.5 340.2L604.4 511.7" fill="none" stroke="#6b7278" stroke-width="1" stroke-linejoin="round" stroke-dasharray="5 4"/><path d="M483.1 348.1L618.1 519.5" fill="none" stroke="#6b7278" stroke-width="1" stroke-linejoin="round" stroke-dasharray="5 4"/><path d="M604.1 453.9L656.9 484.3" fill="none" stroke="#1f6fd0" stroke-width="1.6" stroke-linejoin="round"/><path d="M222.2 233.4L604.1 453.9" fill="none" stroke="#1f6fd0" stroke-width="1.4" stroke-linejoin="round" stroke-dasharray="12 4 2 4"/><circle cx="221" cy="243.5" r="6.5" fill="#8db9ec" stroke="#1f6fd0" stroke-width="2.2"/><circle cx="593.8" cy="458.8" r="6.5" fill="#8db9ec" stroke="#1f6fd0" stroke-width="2.2"/><path d="M492.2 538.8L494.5 520L498.5 500.7L503.9 481.2L510.9 461.5L519.1 442L528.7 422.8L539.5 404.1L551.3 386.2L564.1 369.3L577.7 353.5L591.9 339L606.6 325.9L621.6 314.5L636.8 304.8L652.1 296.9L667.1 291L681.8 287L696 285.1L709.6 285.3L722.4 287.5L734.2 291.7L745 297.9L754.6 306.1L762.8 316L769.8 327.7L775.2 341L779.2 355.7" fill="none" stroke="#1f6fd0" stroke-width="3" stroke-linejoin="round"/><path d="M775.2 341L779.2 355.7" stroke="#1f6fd0" stroke-width="3"/><path d="M779.2 355.7L781 345.9L772.6 348.1z" fill="#1f6fd0"/><rect x="201.2" y="177.8" width="86" height="22" rx="3" fill="#fff" stroke="#9aa1a8"/><text x="244.2" y="193.3" text-anchor="middle" fill="#222" font-weight="700">Front edge</text><rect x="400.1" y="420.5" width="50" height="22" rx="3" fill="#fff" stroke="#9aa1a8"/><text x="425.1" y="436" text-anchor="middle" fill="#222" font-weight="700">Back</text><rect x="625.9" y="493.3" width="70" height="22" rx="3" fill="#fff" stroke="none"/><text x="660.9" y="508.8" text-anchor="middle" fill="#222">Flip axis</text><g><circle cx="196.8" cy="260" r="13" fill="#e8590c" stroke="#fff" stroke-width="2"/><text x="196.8" y="264.6" text-anchor="middle" fill="#fff" font-size="13" font-weight="700">3</text></g><rect x="197.8" y="279" width="46" height="22" rx="3" fill="#fff" stroke="none"/><text x="220.8" y="294.5" text-anchor="middle" fill="#222">Pin 1</text><rect x="538.6" y="444.2" width="46" height="22" rx="3" fill="#fff" stroke="none"/><text x="561.6" y="459.8" text-anchor="middle" fill="#222">Pin 2</text><g><circle cx="654.8" cy="328.8" r="13" fill="#e8590c" stroke="#fff" stroke-width="2"/><text x="654.8" y="333.4" text-anchor="middle" fill="#fff" font-size="13" font-weight="700">2</text></g></svg>
\ No newline at end of file
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -5,3 +5,3 @@
 
-AppWindow(tab: "CAM", type: "Woodworking", selected: "Setup A", hint: "Pins sit in the margin outside the part · the flip axis runs through both") tools: {
+AppWindow(tab: "CAM", type: "Woodworking", selected: "Setup A", hint: "The pins stand beside the part, on the line around which the blank is turned") tools: {
   CamTools(on: "Add setup")
@@ -21,7 +21,3 @@
 } viewport: {
-  ZStack(alignment: .bottomLeading) {
-    Viewport(picture: "DLG-CAM-02/flip.svg", cube: "shared/cube-iso.svg")
-    PushButton("Replay").padding(12)
-  }
-  .id("E2").ref("F-CAM-1.AC4")
+  Viewport(picture: "DLG-CAM-02/flip.svg", cube: "shared/cube-iso.svg").id("E2").ref("F-CAM-1.AC4")
 } right: {
@@ -35,10 +31,11 @@
     HStack(alignment: .top, spacing: 6) {
-      Text("Turn the blank over so that the front edge goes to the back").frame(maxWidth: .infinity, alignment: .leading).id("E5").ref("F-CAM-1.AC5")
+      Text("Turn the blank over so that the front edge goes to the back.").frame(maxWidth: .infinity, alignment: .leading).id("E5").ref("F-CAM-1.AC5")
       Callout(5)
     }
+    PushButton("Replay")
     HStack(spacing: 6) { Text("Registration pins").bold(); Callout(3) }
     FormLayout {
-      FormRow("Pin diameter:") { LineEdit("1/4 in") }
-      FormRow("Pin 1:") { LineEdit("1/4 in from the left edge") }
-      FormRow("Pin 2:") { LineEdit("1/4 in from the right edge") }
+      FormRow("Pin diameter:") { LineEdit("1/4") }
+      FormRow("Pin 1:") { HStack(spacing: 6) { LineEdit("1/4"); Text("from the left edge") } }
+      FormRow("Pin 2:") { HStack(spacing: 6) { LineEdit("1/4"); Text("from the right edge") } }
     }
@@ -49,2 +46,3 @@
     }
+    Text("Cut the pins to 0.61 in or shorter. A longer one stands in the way of the bit.").frame(maxWidth: .infinity, alignment: .leading)
     Spacer()
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
 The flip is the step most often done wrong at the machine, so it is shown, checked and later printed.
+
+**As built (#94).** The pins are typed as a distance from the edge of the blank and are not dragged in the view: the axis is fixed, so one number says it all. The panel also tells how long the pins may be, because a longer one stands in the way of the bit. The outline is cut around the part, so its bit needs room between the part and the pins; when it does not have it, the panel says which margin is enough. The first setup can be turned as well; then nothing was cut before it and no pins are needed.
```
