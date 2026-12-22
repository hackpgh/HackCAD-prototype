---
id: SCR-HELP-03.CR-2
target: SCR-HELP-03
kind: correction
version: 0.16.10
date: 2026-12-21
issue: "#64"
summary: "as built (#64): the hint row ends a tool's hint with its key and holds up to three choice buttons; a recommended value has its reason under it; the error coach fills the card DLG-MODEL-01 with the measured cause, Try <largest size that builds>, the count of later steps and a Details toggle; no coach line, learned hints, slow-preview note, pictures or F1 yet; TC-1 is a Qt test of each built tool's first hint"
pins: [definition@0.11.1]
from: 379440080659
to: 6a05c5fce2b2
---

## Clauses

@ E1 edit
~ What failed, such as "Fillet [-too-]{+1+} [-large-]{+could+} [-for-]{+not+} [-this-]{+be+} [-edge"-]{+built"+} | the failed feature | [-warning-]{+the+} [-triangle-]{+title+} [-and-]{+of the card DLG-MODEL-01 (its E1), with+} the feature's name
@ E2 edit
~ Why, with the measured cause, such as "The edge is 3 mm long and the radius is 2 mm" | the failure's details | [-one-]{+the+} [-sentence,-]{+cause of DLG-MODEL-01 (its E2): plain sentences,+} no [-codes-]{+codes; a failure the coach does not recognise gets a general explanation+}
@ E3 edit
~ First fix button, such as "Try 1.5 mm" | [-a-]{+the largest tidy+} value [-checked-]{+that+} [-to-]{+builds,+} [-work-]{+tried in the evaluator+} |{+ the default button of the card;+} applies it at once{+ as one step that Undo takes back+}
@ E4 edit
~ Second fix [-button,-]{+button+} [-such as "Edit fillet"-]{+"Edit"+} | — | {+the card's Edit (DLG-MODEL-01.E4): +}opens the feature's [-fields-]{+fields, for a failed feature too+}
@ E5 edit
~ "Suppress" [-link-]{+button+} | — |{+ the card's Suppress (DLG-MODEL-01.E5):+} skips the feature and keeps it in the history
@ E6 replace
- "Details" link | the technical message | for a problem report; closed at first
+ "Details" button | the technical message, such as "kernel_failure: BRep_API: command not done" | a toggle under the buttons; the text is hidden until it is pressed
@ S1 edit
~ state no working value found: {+no size builds, or none was found in 0.9 s +}→ E3 is [-replaced-]{+hidden+} [-by-]{+and+} the [-closest-]{+cause+} [-helpful-]{+ends+} [-action,-]{+with what else helps,+} such as [-"Use-]{+using+} a [-chamfer"-]{+chamfer+}
@ S2 edit
~ state lost reference: an edge or face no longer exists → {+the card's missing item (DLG-MODEL-01.E7) with +}"Pick [-the-]{+an+} [-edge-]{+edge"+} [-again";-]{+or "Pick another";+} the closest match is highlighted
@ I1 replace
- entry: a feature fails, or a click on a red feature in the timeline or tree
+ entry: the card DLG-MODEL-01 opens on a failed feature as its I1 says; the coach is read beside the window and fills the card when it arrives
@ I2 replace
- pointing at E3 previews its result
+ E3's tooltip says the size is the largest that builds and that Undo takes it back (no preview yet)
@ A1 edit
~ the card is announced once when it [-opens;-]{+opens+} [-focus-]{+and+} [-stays where-]{+takes+} the [-member-]{+focus,+} [-is-]{+as+} [-working-]{+DLG-MODEL-01.A1 says; Esc gives it back+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -35,6 +35,7 @@
     VStack(alignment: .leading, spacing: 10) {
-      HStack(spacing: 8) { Text("⚠ Fillet too large for this edge").font(.headline).foregroundStyle(.red).id("E1").ref("F-APP-4.AC2"); Callout(1); Spacer(); Text("Fillet 1").foregroundStyle(.secondary); ToolButton("✕") }
+      HStack(spacing: 8) { Text("⚠ Fillet 1 could not be built").font(.headline).foregroundStyle(.red).id("E1").ref("F-APP-4.AC2"); Callout(1); Spacer(); ToolButton("✕") }
       HStack(spacing: 8) { Text("The edge is 3 mm long and the radius is 2 mm").id("E2"); Callout(2) }
-      HStack(spacing: 8) { PushButton("Try 1.5 mm", default: true).id("E3").ref("F-APP-4.AC3"); Callout(3); PushButton("Edit fillet").id("E4"); Callout(4) }
-      HStack(spacing: 8) { Link("Suppress", destination: "#").id("E5"); Callout(5); Link("Details", destination: "#").padding(.leading, 10).id("E6"); Callout(6) }
+      Text("2 more after it").foregroundStyle(.secondary)
+      HStack(spacing: 8) { PushButton("Try 1.5 mm", default: true).id("E3").ref("F-APP-4.AC3"); Callout(3); PushButton("Edit").id("E4"); Callout(4); PushButton("Suppress").id("E5"); Callout(5); PushButton("Undo last change") }
+      HStack(spacing: 8) { PushButton("Details").id("E6"); Callout(6) }
     }
```
