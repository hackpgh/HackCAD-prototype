---
id: A-WOOD-1
title: Cut list and sheet layout
status: active
version: 0.2.0
rev: 0
page: ARCH.1
slot: elements
order: 14
level: component
realizes: [F-WOOD-1, F-WOOD-2, F-WOOD-3, F-WOOD-4, F-WOOD-5, F-WOOD-6, F-WOOD-7, F-WOOD-8]
hash: 650606402db1
---

P1: provides: woodworking feature types — cut from stock, joinery, cabinet, drawers, glue-up, turning and inlay
P2: provides: `cut_list(snapshot)` — part, quantity, stock, finished size, grain and notes such as added tenon length
P3: provides: sheet layout — parts placed on sheets with kerf and grain respected
P4: provides: lumber order — board feet by species and grade with a waste factor
P5: provides: plan set — the pages of a printed plan in order
U1: uses A-EVAL-1 — registers and evaluates woodworking features
U2: uses A-DOC-1 — registers woodworking commands
U3: uses A-LIB-1 — lumber and sheet stock with actual sizes
U4: uses A-PROF-1 — saw kerf and grain defaults, and waste factors
U5: uses A-ASM-1 — quantities, gaps and interference for the test fit
U6: uses A-DRW-1 — plan pages and 1:1 templates
K1: The cut list MUST be computed from the model on demand and MUST NOT be stored in the document
K2: Sizes MUST come from the stock's actual dimensions, not its nominal ones
K3: A layout MUST keep the saw kerf between parts and MUST NOT turn a part against its grain
<!-- file: prose.md -->
The woodworking module. It registers the features a woodworker needs (cut from stock, dado, rabbet, mortise and tenon, dowel, pocket hole, box joint, cabinet, drawers, glue-up, turning profile, inlay) and derives what the shop needs from them: cut list, board feet, sheet count, sheet layout and lumber order (SRC-15#p6, SRC-15#p19).

Each part remembers the stock it was cut from, its grain direction and its cuts, so the cut list is always computed from the model and never stored (SRC-15#p47). Joinery changes both parts of a joint in one step, and a lengthened part shows why in the cut list.

Printed plans are built here from drawing sheets: an overview, one page per part with fractional dimensions, the cut list and optional 1:1 templates.
