---
id: SCR-HELP-01.CR-2
target: SCR-HELP-01
kind: correction
version: 0.16.10
date: 2026-12-21
issue: "#64"
summary: "as built (#64): the hint row ends a tool's hint with its key and holds up to three choice buttons; a recommended value has its reason under it; the error coach fills the card DLG-MODEL-01 with the measured cause, Try <largest size that builds>, the count of later steps and a Details toggle; no coach line, learned hints, slow-preview note, pictures or F1 yet; TC-1 is a Qt test of each built tool's first hint"
pins: [definition@0.11.1]
from: 7c81a3b4a6bd
to: f5b9173c2b2d
---

## Clauses

@ E1 edit
~ Hint sentence with its shortcut, such as "Click a {+flat +}face{+ or a plane+} to sketch on{+ · Esc ends+} it · S" | the active tool, its state and the selection | one [-sentence;-]{+sentence of at most 90 characters in the hint row of SCR-SHELL-02, at the+} bottom of the [-viewport,-]{+viewport+} above the [-timeline-]{+timeline; while a tool is active its shortcut follows " · " at the end+}
@ E2 edit
~ Choice buttons inside the bar | the active tool | {+up to three small buttons right of the sentence, +}such as{+ "Yes · No · Always" for+} "Select the matching one [-too?"-]{+too?";+} [-or-]{+the+} [-"Show-]{+tool+} [-all-]{+hears+} [-·-]{+which+} [-Show-]{+one+} [-dimensions-]{+is+} [-·-]{+clicked;+} [-Show-]{+no+} [-none"-]{+tool+} [-in-]{+offers+} [-a-]{+choices+} [-sketch-]{+yet+}
@ E3 edit
~ Coach line | the last failure | [-a-]{+not+} [-warning-]{+built:+} [-triangle-]{+the coach opens as the card DLG-MODEL-01 (SCR-HELP-03),+} and the [-first-]{+status+} [-sentence-]{+bar+} [-of-]{+says+} [-SCR-HELP-03-]{+"1+} [-with-]{+step+} [-"Show"-]{+to check"+}
@ E4 replace
- "Why" link | the recommendation being shown | opens the one-line reason
+ Reason of a recommendation | the value that HackCAD recommends | one line under the value in the properties panel, such as "fits the M3 screw"; it goes when the member types a value of their own
@ S1 edit
~ state no tool, nothing selected: → the first action for this workspace, such as [-"Click-]{+"Press S, then click+} a plane or a face to [-start"-]{+start a sketch" in an empty project, and "Click to select · Drag turns the view · Option + drag moves it · Shift + drag for a box" otherwise+}
@ S2 edit
~ state learned: the tool was used three times → a short form, such as "Click an edge"{+ (R-TYPE-014; not built yet)+}
@ S3 replace
- state known: the tool was used six times, or guided mode is off → no hint; E2 and E3 still show
+ state known: guided mode is off → no hint, except where the mode needs one; E2 still shows (counting uses is R-TYPE-014, not built yet)
@ S4 edit
~ state slow preview: → "Large model: the preview updates when you let go"{+ (not built yet)+}
@ S5 edit
~ state illustrated hint: the tool has an animation or a note, such as an eccentric spacer → a small picture plays beside the sentence{+ (not built yet)+}
@ I3 edit
~ F1 opens the help topic of the active tool{+ (not built yet)+}
@ A1 edit
~ a new hint is announced politely after 0.5 s without another change{+ (not built yet: the sentence is the accessible text of the hint row)+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -23,2 +23,3 @@
       FormLayout { FormRow("Radius:") { LineEdit("2 mm").state(.focused) } }
+      Text("the largest that fits the 3 mm wall").foregroundStyle(.secondary).id("E4"); Callout(4)
       Spacer()
@@ -34,10 +35,5 @@
       HStack(spacing: 8) {
-        HStack(spacing: 8) { Text("⚠ Fillet too large for this edge").bold().foregroundStyle(.red); PushButton("Show") }.id("E3").ref("F-APP-4.AC1"); Callout(3)
-      }
-      Separator()
-      HStack(spacing: 8) {
-        Text("Click an edge to round it · F").id("E1").ref("F-APP-4.AC1"); Callout(1)
-        Link("Why", destination: "#").id("E4"); Callout(4)
+        Text("Select the matching one too? · F").id("E1").ref("F-APP-4.AC1"); Callout(1)
+        HStack(spacing: 4) { PushButton("Yes"); PushButton("No"); PushButton("Always") }.id("E2"); Callout(2)
         Spacer()
-        PushButton("Select the matching one too?").id("E2"); Callout(2)
       }
```
