---
id: SCR-ASM-02.CR-2
target: SCR-ASM-02
kind: revision
version: pending
date: 2026-12-30
issue: 104
summary: "as built (#104): one panel for Explode and Interference with a button that plays, what is meant to overlap says why, a check that runs can be stopped, and what could not be checked is named; Space does nothing elsewhere"
pins: [definition@0.12.4]
from: 0c0d2d2546e5
to: 345515770aed
---

## Clauses

@ E1 edit
~ Explode slider | joints | From [-Assembled-]{+"Assembled"+} to [-Exploded;-]{+"Exploded", and a button that plays it;+} parts leave along their joint directions, last-joined first
@ E2 replace
- Build order | joints | Numbered list that follows the slider
+ Build order | joints | Numbered list that follows the slider; a step is dragged to another place, or moved with Alt and an arrow key; a part that nothing lets out has a warning
@ E3 edit
~ Include reference parts | - | [-On-]{+"Include reference parts", on+} by default, so that travel envelopes and cameras count
@ E4 edit
~ Overlaps | check result | Pairs with the size of the overlap; {+the largest first, 60 at most and "and 12 more"; +}click to zoom to it, with the overlap drawn red and [-hatched-]{+hatched; left out while there are none+}
@ E5 replace
- Intended fits | fits on features | Press fits and similar, listed apart
+ Intended fits | fits on features, threads, library parts | Press fits, screws in their threads, inserts in their holes and screws of pocket-hole joints, listed apart, each with what it is, such as "Press fit"
@ E6 edit
~ Tightest gap | check result |{+ The two bodies with the least room between them that do not touch:+} "0.2 mm · Front shell to Back shell"
@ E7 replace
- Positions | joints | As shown, All open, or All closed
+ Positions | joints | "Positions" with As shown, All open, or All closed; for the last two the parts are drawn where the check had them while a result is looked at
@ S1 replace
- state not checked: → Check button with the number of bodies
+ state not checked: → the button says how many bodies it looks at, "Check 9 bodies"; while nothing is placed it checks the parts as they stand in Model, and says so
@ S4 edit
~ state out of date: a [-part-]{+part, a joint+} or [-joint-]{+a+} [-moved-]{+fit changed+} → "Moved since this check"{+ above the old result+}
@ S5 insert after S4
+ state checking: → "Checking… You can go on working." and the button is "Stop"
@ S6 insert after S5
+ state incomplete: a body could not be checked, or a joint did not reach its end → "Not checked:" with each name and why, or "Did not reach the end of its joint: Drawer"; the check mark is left out
@ I1 replace
- entry: Explode or Interference in the toolbar
+ entry: Explode or Interference in the toolbar of Assembly, one panel for both; Interference puts the keyboard on the button of the check
@ I2 replace
- While Explode is open, Space switches between assembled and exploded; elsewhere Space repeats the last tool
+ While Explode is open, Space switches between assembled and exploded, the left and right arrows go a step, and Esc closes it with the parts together and the view as it was
@ I3 insert after I2
+ While the panel is open parts can be chosen, but not moved

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -34,2 +34,3 @@
       HStack { Text("Assembled").font(.caption); Spacer(); Text("Exploded").font(.caption) }
+      PushButton("▶ Play")
     }
@@ -45,2 +46,4 @@
     HStack(spacing: 6) { CheckBox("Include reference parts", checked: true).id("E3"); Callout(3) }
+    PushButton("Check 9 bodies")
+    Text("9 bodies checked. 1 overlap.").foregroundStyle(.red)
     VStack(alignment: .leading, spacing: 4) {
```
