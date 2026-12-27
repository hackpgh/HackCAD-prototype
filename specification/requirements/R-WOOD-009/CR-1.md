---
id: R-WOOD-009.CR-1
target: R-WOOD-009
kind: revision
version: pending
date: 2026-12-27
issue: "#77"
summary: "as built (#77): cabinet, drawers and panel from boards"
from: 14db783bb27c
to: ccc21acb35c4
---

## Clauses

@ C2 edit
~ A-LIB-1 MUST give every drawer slide its length, gap per side and travel, and ship a side-mount slide {+in the lengths 8 to 28 in in steps +}of [-22-]{+2+} in with a gap of 1/2 in.
@ C8 edit
~ A-UI-1 MUST show each choice of heights and fronts as a picture, and the opening in section with its gaps [-named-]{+named,+} [-while-]{+for+} [-a-]{+the+} choice [-is-]{+under+} [-hovered.-]{+the pointer or else the chosen one.+}

## Files

```diff
--- a/TC-4.md
+++ b/TC-4.md
@@ -8,3 +8,3 @@
 
-**Given** the Drawers window,
+**Given** the tool Drawers on a cabinet,
 **when** the test hovers Graduated and Overlay,
--- a/prose.md
+++ b/prose.md
@@ -1,4 +1,6 @@
-**Requirement.** Click the cabinet's opening and say how many drawers (1 to 12). Each box is exactly the opening less the gap of the chosen slides on both sides, and as long as the slides. Heights are even, or graduated with the smallest on top; for three drawers the heights are in the proportion 3 : 4 : 5. Overlay fronts cover 3/8 in around the opening; inset fronts sit 1/8 in inside it; neighbouring fronts are 1/8 in apart. Boxes are 1/2 in plywood with rabbets and a 1/4 in bottom, and 1 in lower than their front. Boxes and fronts go to the cut list, slides to the shopping list. Slides that are too long for the cabinet are refused and a shorter one is named. Choices are shown as pictures, with a section of the opening that names each gap.
+**Requirement.** Click the cabinet and say how many drawers (1 to 12). Each box is exactly the opening less the gap of the chosen slides on both sides, and as long as the slides. Heights are even, or graduated with the smallest on top; for three drawers the heights are in the proportion 3 : 4 : 5. Overlay fronts cover 3/8 in around the opening; inset fronts sit 1/8 in inside it; neighbouring fronts are 1/8 in apart. Boxes are 1/2 in plywood with rabbets and a 1/4 in bottom, and 1 in lower than their front. Boxes and fronts go to the cut list, slides to the shopping list. Slides that are too long for the cabinet are refused and a shorter one is named. Unless the member picks slides, the longest that fits are taken. Choices are shown as pictures, with a section of the opening that names each gap.
 
-**Rationale.** For the mill stand (SRC-23#p7) the opening is 19.58 in wide, so a box is 18.58 in. The proportion for graduated drawers, the gaps between fronts, the box height and the 1/2 in behind the slides are assumed.
+**Rationale.** For the mill stand (SRC-23#p7) the opening is 19.58 in wide, so a box is 18.58 in. The slides follow the Knape & Vogt 8400, a common full-extension side-mount slide: lengths of 8 to 28 in in steps of 2, 1/2 in of room on each side (up to 0.03 in more), and a travel about equal to the length (catalogue pages 3 and 9, https://cdn.shopify.com/s/files/1/0692/2154/8145/files/OL3289.pdf). Hinges for an overlay of 3/8 in are a standard article (https://www.barkerdoor.com/3-8-overlay-hinges-s/141.htm). For inset doors a gap of up to 1/8 in is called an industry standard (https://www.popularwoodworking.com/techniques/how-to-install-a-cabinet-door/); no source was found for drawers. A groove of 1/4 × 1/4 in for the bottom is in https://www.popularwoodworking.com/techniques/four-good-ways-to-build-drawers/. All checked on 2026-12-27. The proportion for graduated drawers, the 1/8 in between fronts, the box height, the place of the bottom's groove 1/2 in above the lower edge and the 1/2 in behind the slides are assumed.
+
+**As built (#77).** The project keeps its own copy of the slides it uses. A pair of slides is one bought body with a solid for each side. The sheets of boxes and bottoms can be changed part by part afterwards. The screws that hold the front to its box and the slides to the wood are not modelled. When the cabinet becomes too small for its drawers, the drawers' step says why, and the cabinet stays as it was asked for.
 
```
