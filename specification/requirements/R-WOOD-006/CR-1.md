---
id: R-WOOD-006.CR-1
target: R-WOOD-006
kind: revision
version: pending
date: 2026-12-26
issue: "#76"
summary: "as built (#76): joinery"
from: 066d7abd59d9
to: 0dca1eb2d6c9
---

## Clauses

@ C1 edit
~ A-EVAL-1 MUST make for a mortise and tenon a tenon on the end of the second part, centred on its thickness, by default one third of its thickness rounded to 1/16 in thick, 1 in [-long-]{+long, or shorter where the first part is too thin for it,+} and with shoulders of 1/4 in all round, and cut the matching mortise in the first part.
@ C5 edit
~ A-EVAL-1 MUST drill for a dowel joint matching holes in both parts, by default 3/8 in wide, 1 in deep in each part, two of them 1 in from the [-edges and-]{+edges,+} more at no more than 6 in [-apart.-]{+apart, and one in the middle of an end too narrow for two.+}
@ C6 edit
~ A-EVAL-1 MUST drill for pocket holes angled holes at 15° into the second part towards the first, [-by-]{+spaced+} [-default-]{+as+} [-two,-]{+dowels+} [-1 in from its edges and more at no more than 6 in apart,-]{+are,+} and add the [-pocket-]{+screws+} [-screws-]{+of the joint+} as {+one +}bought [-parts.-]{+body with a solid for each.+}
@ C9 insert after C8
+ A-EVAL-1 MUST drill the pocket holes in the lower broad face of a level part, in the face towards the middle of the first part otherwise, and in the opposite face on request.

## Files

```diff
--- a/TC-3.md
+++ b/TC-3.md
@@ -10,2 +10,2 @@
 **when** a dowel joint and, separately, a pocket-hole joint is made,
-**then** each has 3 fasteners, at 1, 7 and 13 in; the dowel holes are coaxial, 3/8 in wide and 1 in deep in both parts (with the side 1 1/2 in thick); the pocket holes are at 15° ± 0.01° and three screws are added as bought parts.
+**then** each has 3 fasteners, at 1, 7 and 13 in; the dowel holes are coaxial, 3/8 in wide and 1 in deep in both parts (with the side 1 1/2 in thick); the pocket holes are at 15° ± 0.01° and three screws are added as one bought body.
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 - **Dowel:** matching 3/8 in holes, 1 in deep in each part, two or more: 1 in from the edges and no more than 6 in apart.
-- **Pocket hole:** holes at 15° from the back of one part into the other, spaced the same way. The screws are added to the shopping list.
+- **Pocket hole:** holes at 15° from the back of one part into the other, spaced the same way, on the side where they are least seen: under a level part, inside a frame. The other face can be chosen. The screws are added to the project as a bought body, for the shopping list.
 
@@ -6,3 +6,5 @@
 
-**Rationale.** The tenon of 1/4 in by 1 in with shoulders all round is from SRC-26#p10: 1/4 is a third of 3/4. The 15° angle is that of common pocket-hole jigs. Shoulder width, dowel sizes, spacing and the wood that must remain are assumed.
+**Rationale.** The tenon of 1/4 in by 1 in with shoulders all round is from SRC-26#p10: 1/4 is a third of 3/4. A third of the thickness is also the common rule for a mortise and tenon (Wikipedia, "Mortise and tenon"), and 15° the usual angle of a pocket hole (Wikipedia, "Pocket-hole joinery"). The length of a screw follows the chart in the manuals of the maker Kreg: 1 in for 1/2 in boards, 1 1/4 in for 3/4 in, 1 1/2 in up to 1 1/2 in and 2 1/2 in for 1 1/2 in. A 3/8 in dowel is a common size (Dowelmax). All checked on 2026-12-26. Shoulder width, the depth and spacing of dowels, the sizes of the pocket and the wood that must remain are assumed.
+
+**As built (#76).** "Apply to all" makes one step for each pair, in one undo step and with a common `group`, so a change of one can go to all. Pairs are alike when their stock, the size of their contact and the way they meet are the same, also mirrored. Mortises that meet are a warning on both joints, not a refusal, as the tenons can still be shortened or mitred. The screws have the process `bought`; the view `joints` gives their number and length. They need no hole in the first part, as pocket screws cut their own.
 
```
