---
id: A-ELEC-2
title: Automatic layout and routing
status: active
version: 0.2.0
rev: 0
page: ARCH.1
slot: elements
order: 21
level: component
realizes: [F-ELEC-2, F-ELEC-4]
hash: c7b30c35831b
---

P1: provides: `place(board, seed, priority)` — positions for the free parts
P2: provides: `route(board, nets)` — traces and jumpers, and the connections it could not make with what is in the way
P3: provides: route assist — one net with push-and-shove, as a preview
P4: provides: live re-route — the nets of a moved part, while it is being dragged
P5: provides: result card — connections made out of total, jumpers, board size and design check
U1: uses A-ELEC-1 — netlist, boards, rules and design check
U2: uses A-ASM-1 — which directions each part is free to move in
K1: Placed and locked parts and locked traces MUST NOT be moved
K2: The same board, seed and settings MUST give the same result
K3: Every trace it makes MUST meet the board's width and clearance rules
K4: Layout MUST run on a worker thread and MUST be cancellable; a cancelled run leaves the board unchanged
K5: GPL routing code MUST NOT be linked into HackCAD
