---
id: DLG-ELEC-07.CR-3
target: DLG-ELEC-07
kind: revision
version: pending
date: 2027-01-01
issue: 124
summary: "As built (#124): the photo has a window of its own, opened from the panel, with refusals and keys"
pins: [definition@0.12.4]
from: e9190095a036
to: 463d20ef9429
---

## Clauses

@ meta.serves
- [F-ELEC-9 (E1 E2 E3 E4 I2), F-ELEC-7 (E5 E6 E7 E8 S2 S3 I3)]
+ [F-ELEC-9 (E1 E2 E3 E4 I2), F-ELEC-7 (E5 E6 E7 E8 E9 S2 S3 S4 I3 A2)]
@ E5 replace
- Photo | `.jpg`, `.png`, `.heic` | a page of its own: "Take the photo from straight above, with a ruler beside the board." Not built yet (#124)
+ Photo | `.jpg`, `.png`, and `.heic` on a Mac | the large area of the window Board from a photo; while it is empty: "Take the photo from straight above, with a ruler beside the board."; below it "Open photo…", the name of the file, "Zoom out", "Zoom in" and "Whole photo"; the wheel zooms too, and dragging with another mouse button moves the photo
@ E6 edit
~ Ruler line | two points on the ruler and the length between them | sets the [-scale.-]{+scale:+} [-Not-]{+drag+} [-built-]{+from+} [-yet-]{+one+} [-(#124)-]{+mark of the ruler to another, then type "Length on the ruler"+}
@ E7 replace
- Trace tools | outline, hole, port | drawn over the photo; each stays editable. Not built yet (#124)
+ Trace tools | "Outline", "Hole", "Port" | drawn over the photo; each mark can be dragged, moved with the arrow keys and removed with Delete; the outline is the four corners of the board, a hole is dragged from its middle to its rim, a port is a box around it
@ E8 edit
~ True size | the board's measured length | corrects the scale: "You traced 98.6 mm. Type the real [-length."-]{+length.";+} [-Not-]{+everything+} [-built-]{+traced+} [-yet-]{+is+} [-(#124)-]{+scaled with it+}
@ E9 insert after E8
+ Board from a photo… | a button at the top of the panel | opens the window with E5 to E8; "Use these measurements" fills in the size, the holes and the ports of the panel, where each number can still be changed, and the heights of ports are typed
@ S2 edit
~ state no scale yet: → trace tools are disabled with "Mark the ruler first."[- Not built yet (#124)-]
@ S3 edit
~ state ruler and true size disagree by more than 3%: → "The photo may be tilted. Check the ruler line." ; the typed size is [-used. Not built yet (#124)-]{+used+}
@ S4 insert after S3
+ state photo refused: a damaged or far too large file, or one that is no photo → a sentence says why, and the photo that was open stays; the window can be used while a photo is read
@ I3 edit
~ exit: the photo is not kept in the project unless "Keep the [-photo"-]{+photo in the project"+} is ticked. [-Not-]{+"It+} [-built-]{+is+} [-yet-]{+stored+} [-(#124)-]{+without the place, the date and the camera, which are in most photos.", and without the name of its file+}
@ A2 insert after A1
+ marks on the photo are set with Space, moved with the arrow keys, chosen with Page Up and Page Down and removed with Delete

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -25,3 +25,3 @@
     Label("Reference board").bold()
-    SegmentedControl(items: ["Type measurements", "Board from photo"], selection: "Type measurements")
+    HBoxLayout(spacing: 5) { PushButton("Board from a photo…").id("E9"); Callout(9); Spacer() }
     HBoxLayout(spacing: 6) { Label("Size").bold(); Callout(1) }
@@ -56,20 +56,25 @@
 } states: {
-  OtherState(when: "The page Board from photo", width: 860) {
+  OtherState(when: "The window Board from a photo", width: 860) {
     HStack(alignment: .top, spacing: 16) {
-      Image("DLG-ELEC-07/photo.svg").resizable().frame(width: 470, height: 270).id("E6")
+      VStack(alignment: .leading, spacing: 8) {
+        Image("DLG-ELEC-07/photo.svg").resizable().frame(width: 470, height: 270).id("E5")
+        HBoxLayout(spacing: 6) { PushButton("Open photo…"); Label("controller.jpg"); Spacer(); PushButton("Zoom out"); PushButton("Zoom in"); PushButton("Whole photo"); Callout(5) }
+        Text("Take the photo from straight above, with a ruler beside the board.").font(.caption).foregroundStyle(.secondary)
+      }
+      .frame(width: 480)
       VBoxLayout(spacing: 9) {
-        HBoxLayout(spacing: 6) {
-          VBoxLayout(spacing: 6) {
-            Text("Take the photo from straight above, with a ruler beside the board.")
-            HBoxLayout(spacing: 6) { LineEdit("controller.jpg"); PushButton("Browse…") }
-          }
-          .id("E5")
-          Callout(5)
+        HBoxLayout(spacing: 6) { PushButton("Ruler line"); Callout(6); Spacer() }
+        HBoxLayout(spacing: 6) { Label("Length on the ruler"); LineEdit("100 mm") }.id("E6")
+        HBoxLayout(spacing: 6) { HBoxLayout(spacing: 2) { PushButton("Outline", checked: true); PushButton("Hole"); PushButton("Port") }.id("E7"); Callout(7); Spacer() }
+        Separator()
+        VBoxLayout(spacing: 6) {
+          Text("You traced 98.6 mm. Type the real length.")
+          HBoxLayout(spacing: 6) { Label("True size"); LineEdit("100 mm").state(.focused); Callout(8) }
         }
-        HBoxLayout(spacing: 6) { Label("Ruler line:"); LineEdit("100 mm") }
-        HBoxLayout(spacing: 6) { Label("Trace:"); HBoxLayout(spacing: 2) { PushButton("Outline", checked: true); PushButton("Hole"); PushButton("Port") }.id("E7"); Callout(7); Spacer() }
+        .id("E8")
+        Text("The board is 100 mm × 70 mm. 2 holes, 1 port")
         Separator()
-        Text("You traced 98.6 mm. Type the real length.")
-        HBoxLayout(spacing: 6) { Label("True size:"); LineEdit("100 mm").state(.focused).id("E8"); Callout(8) }
-        CheckBox("Keep the photo")
+        CheckBox("Keep the photo in the project")
+        Text("It is stored without the place, the date and the camera, which are in most photos.").font(.caption).foregroundStyle(.secondary)
+        HBoxLayout(spacing: 6) { Spacer(); PushButton("Cancel"); PushButton("Use these measurements", default: true) }
       }
--- a/prose.md
+++ b/prose.md
@@ -1 +1 @@
-This dialog describes a board that is not in the library, either by typing its measurements or by tracing a phone photo taken over a ruler.
+This dialog describes a board that is not in the library, by typing its measurements. A button fills them in from a phone photo that was taken over a ruler: it opens a window of its own, because tracing needs room. The ruler gives the scale while tracing, and the true length of the board, typed at the end, gives the sizes. HackCAD finds no outlines by itself.
```
