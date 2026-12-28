---
id: A-WOOD-1
title: Woodworking
status: active
version: pending
rev: 4
page: ARCH.1
slot: elements
order: 14
level: component
realizes: [F-WOOD-1, F-WOOD-2, F-WOOD-3, F-WOOD-4, F-WOOD-5, F-WOOD-6, F-WOOD-7, F-WOOD-8]
hash: b72efbbb7615
refs: [A-ASM-1, A-DOC-1, A-DRW-1, A-EVAL-1, A-KERN-1, A-LIB-1, A-PROF-1]
---

P1: provides: woodworking feature types as history steps — cut from stock (`stock_cut`), panel from boards (`glue_up`), joint (`joint`), cabinet (`cabinet`, `panel`), drawers (`drawers`, `slides`), turned part (`turning`) and inlay (`inlay`)
P2: provides: cut list — the view `cut_list` with part, quantity, stock, finished or rough size, grain and notes such as added tenon length, and `cut_list_csv` with the same as text
P3: provides: sheet layout — the view `sheet_layout` with parts placed on sheets with kerf and grain respected
P4: provides: lumber order — the view `lumber_order` with board feet, pieces, lengths or sheets for each stock, and the command `set_cut_list` for the waste factor, the kerf and the grain
P5: provides: plan set — the view `plan_set` with the sheets, their pages in order and the templates, and the command `set_plan_set` for the paper, the order and what is left out
P6: provides: stocks of a project — the commands `use_stock`, `change_stock`, `add_stock_cut` and `edit_stock_cut`, for a length of metal `add_stock_bar` and `edit_stock_bar` (the step `stock_bar`), and the views `stock` and `stock_cuts`; the project keeps a copy of each stock
P7: provides: panels from boards — `add_glue_up`, `edit_glue_up` and the views `glue_ups` and `glue_up_preview`
P8: provides: joints — `add_joint`, `edit_joint`, the views `joints` and `joint_preview`, and the parts that got longer
P9: provides: cabinets and drawers — `add_cabinet`, `edit_cabinet`, `add_drawers`, `edit_drawers`, `edit_panel`, the view `cabinets` and `cabinet_preview`
P10: provides: test fit and build order — the views `test_fit` and `build_order` and the commands `fix_fit` and `set_build_order`
U1: uses A-EVAL-1 — registers and evaluates woodworking features
U2: uses A-DOC-1 — registers woodworking commands
U3: uses A-LIB-1 — lumber and sheet stock with actual sizes
U4: uses A-PROF-1 — saw kerf and grain defaults
U5: uses A-ASM-1 — quantities of placed parts
U6: uses A-DRW-1 — plan pages and 1:1 templates
U7: uses A-KERN-1 — overlaps, distances and the shapes of parts before and after a joint
K1: The cut list MUST be computed from the model on demand and MUST NOT be stored in the document
K2: Sizes MUST come from the stock's actual dimensions, not its nominal ones
K3: A layout MUST keep the saw kerf between parts and MUST NOT turn a part against its grain
