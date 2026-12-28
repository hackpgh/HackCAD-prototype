The woodworking module. It registers the features a woodworker needs (cut from stock, dado, rabbet, mortise and tenon, dowel, pocket hole, box joint, cabinet, drawers, glue-up, turning profile, inlay) and derives what the shop needs from them: cut list, board feet, sheet count, sheet layout and lumber order (SRC-15#p6, SRC-15#p19).

Each part remembers the stock it was cut from, its grain direction and its cuts, so the cut list is always computed from the model and never stored (SRC-15#p47). Joinery changes both parts of a joint in one step, and a lengthened part shows why in the cut list.

Printed plans are built here from drawing sheets: an overview, one page per part with fractional dimensions, the cut list and optional 1:1 templates.

The code is in the core modules `stock`, `joints`, `cabinets`, `assembly` and `plans`, with the saw profiles in `saws` (A-PROF-1). Cabinets use the joints of the module `joints` and drawer slides from the library. The cut list, the order and the layout are in `stock`, the pages of the plans in `plans`; they are views that stand apart: they work on a snapshot in the background and can be stopped. The shell puts the pages of the core on paper and into the PDF.
