---
id: R-DRW-008.CR-1
target: R-DRW-008
kind: correction
version: pending
date: 2026-12-25
issue: "#72"
summary: "as built (#72): hole tables in the window, their tags and point 0,0, and the symbols of callouts"
from: 69b7c00d1e49
to: 5da26d786058
---

## Clauses

@ C1 edit
~ A-DRW-1 MUST list every hole whose axis is perpendicular to the chosen view and that opens towards the viewer, one row per hole, with the columns Hole, X, Y, Size and [-Depth.-]{+Depth, whether a hole step or a cut-out circle made it. A slotted hole has a row with its width and length, 5.5 × 20 SLOT.+}
@ C2 edit
~ A-DRW-1 MUST tag holes with a letter for each distinct size and type and a number within it (A1, A2, [-B1),-]{+B1; no letters I, O and Q),+} ordered by size from small to large, then from left to right and bottom to top.
@ C3 edit
~ A-DRW-1 MUST measure X and Y from the lower left corner of the part's outline in that view, or from a [-point-]{+corner or the middle of a round edge that+} the member picks, and mark that point as 0,0 on the view.{+ When what was picked is gone, it MUST measure from where that was last and say so.+}
@ C5 edit
~ A-DRW-1 MUST place each tag beside its hole without covering another tag or a visible [-edge.-]{+edge, with a line to the hole when it stands farther off. Where the sheet has no such place, a tag MAY cover an edge but no other text.+}
@ C6 edit
~ A-DRW-1 MUST update rows, tags and positions after a rebuild and keep the tags of holes that did not change size or type.{+ A tag that was given MUST NOT be given to another hole.+}
@ C8 insert after C7
+ A-DRW-1 MUST give a view at most one table, refuse one for a section, a detail or an isometric view, and take the table away with its view.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** The hole table lists every hole that opens towards the chosen view: its tag, X and Y, size and depth. Holes of the same size and type share a letter and are numbered, A1, A2, B1, from the smallest size up, then left to right and bottom to top. X and Y are measured from the lower left corner of the part, or another point the member picks; that point is marked 0,0. A hole right through says THRU. Tags stand beside their holes. When a hole moves or changes, its row follows; unchanged holes keep their tags, so notes made in the shop stay valid. A view without holes gets a message.
+**Requirement.** The hole table lists every hole that opens towards the chosen view: its tag, X and Y, size and depth. Holes of the same size and type share a letter and are numbered, A1, A2, B1, from the smallest size up, then left to right and bottom to top. X and Y are measured from the lower left corner of the part, or another point the member picks; that point is marked 0,0. A hole right through says THRU. Tags stand beside their holes. When a hole moves or changes, its row follows; unchanged holes keep their tags, so notes made in the shop stay valid, and the tag of a hole that is gone is not used again. A view without holes gets a message. Each flat view can have one table; sections, details and isometric views have none.
 
```
