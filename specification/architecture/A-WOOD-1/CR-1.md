---
id: A-WOOD-1.CR-1
target: A-WOOD-1
kind: clarification
version: 0.21.3
date: 2026-12-27
issue: "#371"
summary: "specification audit (#371): woodworking, fabrication, stock and architecture items as built; test cases backfilled; criteria linked to their clauses"
from: 650606402db1
to: 234afcc47aa3
---

## Clauses

@ meta.title
- Cut list and sheet layout
+ Woodworking
@ P1 edit
~ provides: woodworking feature types {+as history steps +}— cut from [-stock,-]{+stock+} [-joinery,-]{+(`stock_cut`),+} [-cabinet,-]{+panel+} [-drawers,-]{+from+} [-glue-up,-]{+boards (`glue_up`), joint (`joint`), cabinet (`cabinet`, `panel`), drawers (`drawers`, `slides`);+} turning and inlay{+ later+}
@ P6 insert after P5
+ provides: stocks of a project — the commands `use_stock`, `change_stock`, `add_stock_cut` and `edit_stock_cut` and the views `stock` and `stock_cuts`; the project keeps a copy of each stock
@ P7 insert after P6
+ provides: panels from boards — `add_glue_up`, `edit_glue_up` and the views `glue_ups` and `glue_up_preview`
@ P8 insert after P7
+ provides: joints — `add_joint`, `edit_joint`, the views `joints` and `joint_preview`, and the parts that got longer
@ P9 insert after P8
+ provides: cabinets and drawers — `add_cabinet`, `edit_cabinet`, `add_drawers`, `edit_drawers`, `edit_panel`, the view `cabinets` and `cabinet_preview`
@ P10 insert after P9
+ provides: test fit and build order — the views `test_fit` and `build_order` and the commands `fix_fit` and `set_build_order`
@ U5 edit
~ uses A-ASM-1 — [-quantities,-]{+quantities+} [-gaps-]{+of+} [-and-]{+placed+} [-interference for the test fit-]{+parts+}
@ U7 insert after U6
+ uses A-KERN-1 — overlaps, distances and the shapes of parts before and after a joint

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 Printed plans are built here from drawing sheets: an overview, one page per part with fractional dimensions, the cut list and optional 1:1 templates.
+
+The code is in the core modules `stock`, `joints`, `cabinets` and `assembly`, with the saw profiles in `saws` (A-PROF-1). Cabinets use the joints of the module `joints` and drawer slides from the library. Built so far: stocks, cut from stock, panels from boards, joints, cabinets, drawers, test fit and build order; the cut list, the layout, the order and the plans are not built yet.
```
