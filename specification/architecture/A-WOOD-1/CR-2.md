---
id: A-WOOD-1.CR-2
target: A-WOOD-1
kind: correction
version: pending
date: 2026-12-27
issue: "#81"
summary: "as built (#81): cut list, order and layout are the views cut_list, cut_list_csv, lumber_order and sheet_layout with the command set_cut_list; the waste is not taken from a profile"
from: 234afcc47aa3
to: 2b0f6330483b
---

## Clauses

@ P1 edit
~ provides: woodworking feature types as history steps — cut from stock (`stock_cut`), panel from boards (`glue_up`), joint (`joint`), cabinet (`cabinet`, `panel`), drawers (`drawers`, [-`slides`);-]{+`slides`),+} [-turning-]{+turned part (`turning`)+} and inlay [-later-]{+(`inlay`)+}
@ P2 edit
~ provides: [-`cut_list(snapshot)`-]{+cut list+} —{+ the view `cut_list` with+} part, quantity, stock, finished{+ or rough+} size, grain and notes such as added tenon [-length-]{+length, and `cut_list_csv` with the same as text+}
@ P3 edit
~ provides: sheet layout —{+ the view `sheet_layout` with+} parts placed on sheets with kerf and grain respected
@ P4 replace
- provides: lumber order — board feet by species and grade with a waste factor
+ provides: lumber order — the view `lumber_order` with board feet, pieces, lengths or sheets for each stock, and the command `set_cut_list` for the waste factor, the kerf and the grain
@ U4 edit
~ uses A-PROF-1 — saw kerf and grain [-defaults, and waste factors-]{+defaults+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -6,2 +6,2 @@
 
-The code is in the core modules `stock`, `joints`, `cabinets` and `assembly`, with the saw profiles in `saws` (A-PROF-1). Cabinets use the joints of the module `joints` and drawer slides from the library. Built so far: stocks, cut from stock, panels from boards, joints, cabinets, drawers, test fit and build order; the cut list, the layout, the order and the plans are not built yet.
+The code is in the core modules `stock`, `joints`, `cabinets` and `assembly`, with the saw profiles in `saws` (A-PROF-1). Cabinets use the joints of the module `joints` and drawer slides from the library. The cut list, the order and the layout are in `stock` and are views that stand apart: they work on a snapshot in the background and can be stopped. Everything but the plans is built.
```
