---
id: DLG-MODEL-01.CR-2
target: DLG-MODEL-01
kind: revision
version: 0.8.10
date: 2026-12-16
issue: "#28"
summary: "as built (#28): names, references, their repair and the corpus as they are made; the dialog shows one missing item at a time"
pins: [definition@0.4.3]
from: 136a6bd4e842
to: df909cdc584b
---

## Clauses

@ E1 edit
~ Title | the step and what is wrong | "Fillet 2 could not be [-built".-]{+built"; for a sketch, which keeps its last place, "Check Sketch 1" in amber.+}
@ E2 edit
~ Cause | one [-sentence-]{+or two sentences+} with the measured reason{+ and what to do+} | "The radius 5 mm is larger than the 3 mm wall beside this edge."
@ E4 edit
~ Edit | button | opens the step's panel with the failing field [-selected.-]{+selected, or the sketch; while a step has no panel yet, it is disabled and its tooltip says so.+}
@ E5 edit
~ Suppress | button | skips the step and builds the later [-ones.-]{+ones; while nothing switches a step off yet, it is disabled and its tooltip says so.+}
@ E6 edit
~ Undo last change | [-link-]{+button+} | takes back the [-edit-]{+last+} [-that-]{+change;+} [-caused-]{+its+} [-the-]{+tooltip+} [-failure.-]{+names it.+}
@ E7 edit
~ Missing item [-list -]| {+a box with +}one[- row per-] lost face or edge {+at a time, with arrows and "1 +}of [-the-]{+3"+} [-step-]{+when there are more+} | "Edge between Top face and Side 3 · was made by Extrude 1", {+under it "Closest match: Edge between Top face and Side 4 · 92 % alike", +}with "Use this one" and "Pick [-another".-]{+another", and for a shape that follows an edge "Keep its shape".+}
@ E8 edit
~ Closest match | the best candidate, outlined in amber in the viewport with a dashed line from where the old one [-was-]{+was, which is marked with a cross; further candidates have a thin outline+} | shown [-while-]{+for+} [-its-]{+the+} [-row-]{+item+} [-is-]{+in+} [-selected.-]{+E7.+}
@ E9 edit
~ Looks right / Pick another | {+in E7, +}for [-a-]{+an+} [-step-]{+item+} that was matched by likeness | [-confirm-]{+"Looks+} [-or-]{+right"+} [-replace-]{+accepts+} the [-match.-]{+match, "Pick another" replaces it.+}
@ S3 edit
~ nothing similar: E7 says "Nothing similar was found · click an edge in the [-model",-]{+model"+} [-and-]{+(or "a flat face"),+} "Use this one" is [-hidden.-]{+hidden, the button reads "Pick an edge", and picking has already started.+}
@ S4 edit
~ likely match: title "Check Fillet 2", [-cause-]{+E2+} [-"One-]{+says+} [-edge-]{+what+} was [-matched-]{+not+} [-by-]{+found,+} [-likeness-]{+E7+} [-after-]{+has+} [-Sketch-]{+the+} [-1 changed",-]{+match+} and [-E9.-]{+E9; a sketch stays where it was until the match is accepted.+}
@ I1 edit
~ entry: Fix [-or-]{+in+} [-Check-]{+the+} [-on-]{+banner+} [-a-]{+of SCR-MODEL-01, its "1+} step {+to check" in the status bar, +}or [-chip.-]{+"Fix Fillet 2" and "Check Sketch 1" in the command search.+} The coach is a card [-beside-]{+at+} the [-step,-]{+lower left of the viewport, half as wide as that and at most 480,+} not a modal window; the viewport stays usable.
@ I4 edit
~ Esc{+ ends picking, and otherwise+} closes the [-card;-]{+card, as its ✕ does;+} the step keeps its mark.
@ A2 edit
~ [-candidates-]{+the+} [-can-]{+up+} [-be-]{+and+} [-stepped-]{+down keys step+} through [-with -]the [-arrow keys,-]{+candidates,+} and each is named ("Edge between Top face and Side [-4").-]{+4"); the left and right keys and Tab go through the buttons.+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -25,6 +25,7 @@
       VStack { FloatCard(width: 480) {
-        HStack(spacing: 8) { Text("⚠ Fillet 2 could not be built").font(.headline).foregroundStyle(.red); Spacer() }
+        HStack(spacing: 8) { Text("⚠ Fillet 2 could not be built").font(.headline).foregroundStyle(.red); Spacer(); Text("✕") }
         Text("The edge this step rounds is gone after Sketch 1 changed.")
         VStack(alignment: .leading, spacing: 8) {
-          HStack(spacing: 8) { Text("Edge between Top face and Side 3 · was made by Extrude 1").bold(); Spacer() }
+          HStack(spacing: 8) { Text("Edge between Top face and Side 3 · was made by Extrude 1").bold(); Spacer(); Text("‹ 1 of 2 ›") }
+          Text("Closest match: Edge between Top face and Side 4 · 92 % alike")
           HStack(spacing: 8) { PushButton("Use this one", default: true); PushButton("Pick another"); Callout(7); Spacer() }
@@ -32,3 +33,3 @@
         .padding(8).background(.orange.opacity(0.15)).border(.orange).cornerRadius(3).id("E7")
-        HStack(spacing: 8) { PushButton("Edit"); PushButton("Suppress"); Spacer(); Link("Undo last change", destination: "#") }
+        HStack(spacing: 8) { PushButton("Edit"); PushButton("Suppress"); PushButton("Undo last change"); Spacer() }
       }
@@ -48,7 +49,8 @@
     HStack(spacing: 8) { PushButton("Try 1.5 mm", default: true).id("E3"); Callout(3); PushButton("Edit").id("E4"); Callout(4); PushButton("Suppress").id("E5"); Callout(5) }
-    HStack(spacing: 8) { Link("Undo last change", destination: "#").id("E6"); Callout(6) }
+    HStack(spacing: 8) { PushButton("Undo last change").id("E6"); Callout(6) }
   }
   StatePanel(caption: "The card after a likely match", width: 470) {
-    HStack(spacing: 8) { Image(systemName: "exclamationmark.circle").foregroundStyle(.orange); Text("Check Fillet 2").font(.headline) }
-    Text("One edge was matched by likeness after Sketch 1 changed")
+    HStack(spacing: 8) { Image(systemName: "exclamationmark.circle").foregroundStyle(.orange); Text("Check Fillet 2").font(.headline).foregroundStyle(.orange) }
+    Text("The edge this step rounds is not there any more.")
+    Text("Closest match: Edge between Top face and Side 4 · 92 % alike")
     HStack(spacing: 8) { HStack(spacing: 8) { PushButton("Looks right", default: true); PushButton("Pick another") }.id("E9"); Callout(9) }
--- a/prose.md
+++ b/prose.md
@@ -2,2 +2,4 @@
 
-When a step lost a face or edge, the card says in plain words which one and which step made it, and points at the closest match. While the member picks, the viewport shows the part as it is just before the failed step, because only those faces and edges can be used. When HackCAD already used a likely match, the card asks the member to confirm it.
+When a step lost a face or edge, the card says in plain words which one and which step made it, and points at the closest match. While the member picks, the viewport shows the part as it is just before the failed step, because only those faces and edges can be used. When HackCAD already used a likely match, the card asks the member to confirm it. A sketch, or a shape that follows an edge, is not moved to a match before that: it can stay where it was.
+
+An item is shown alone, not in a list, so that the card stays small and the view shows one old place and its candidates at a time.
```
