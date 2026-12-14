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
