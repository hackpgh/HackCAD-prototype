---
id: A-CAM-1
title: Toolpath engine
status: active
version: pending
rev: 6
page: ARCH.1
slot: elements
order: 17
level: component
realizes: [F-CAM-1, F-CAM-2, F-CAM-3, F-CAM-7, F-CAM-8]
hash: 1b4c9d3563aa
refs: [A-DOC-1, A-ELEC-1, A-EVAL-1, A-KERN-1, A-PROF-1, A-XCH-1]
---

P1: provides: the view `toolpaths` — for each operation its moves, layers, time, warnings and the places that the bit does not reach, or the reason why there is no path; cancellable, and only what changed is worked out again; built for every cut from above with a flat, a pointed or a drilling bit, pin holes included, and for the isolation of a circuit board; not for reliefs, which a job names as left uncut
P2: provides: operations from model features, and the explanation of each
P3: provides: tool recommendation with its reason, and feeds and speeds in Gentle, Normal and Fast
P4: provides: two-sided setups — the commands `add_setup` and `change_setup` with flip axis and registration pins, the pin alignment check, and the views `setup_turn`, which gives the turn as words and pictures, and `side_export`, which draws one side as DXF or SVG
P5: provides: reliefs — the commands `add_carved_relief` and `edit_carved_relief`, which make a body from a depth picture, flat or round a cylinder or a cone; the view `depths_of_model`, which makes a depth picture of a body or an imported mesh beside the rebuild, and `depths_of_relief`, which gives back the one that a relief was made from; a job does not cut them yet
P6: provides: board milling job — isolation per side, one drill operation per hole size, and outline with tabs last: the commands `import_board` and `add_board_job`, and the views `board_import`, which says what the files hold before anything is made, and `board_milling`, which gives the width of a cut, the narrow gaps and what would fit; from imported files, not yet from a board of the project
P7: provides: machining jobs — the commands that add, change and delete jobs, setups and operations, and the views `jobs` and `job_plan`, which work out the blank, the zero, the reach of the machine and the reasons a job is not ready
P8: provides: the tool library of starter, space and member bits, the view of which bit suits a cut, and the command `renumber_tools`
U1: uses A-DOC-1 — job, setup and operation commands
U2: uses A-EVAL-1 — the finished and as-cast shapes and their machining intent
U3: uses A-KERN-1 — face outlines, sections and surface meshes
U4: uses A-PROF-1 — machine limits, tool library and presets
U5: uses A-ELEC-1 — copper, drill and outline layers, and the design check result
U6: uses A-XCH-1 — copper layers imported from SVG or DXF
K1: 2.5D operations MUST be recomputed in under 2 s after a model edit
K2: A 300 × 300 mm relief at 0.1 mm resolution SHOULD finish in under 60 s, in the background, and MUST be cancellable
K3: A toolpath MUST NOT cut into the finished part by more than 0.01 mm
K4: A space where the tool does not fit MUST be reported, not skipped silently
K5: A board with an unresolved design check error MUST NOT get a job that can be posted
