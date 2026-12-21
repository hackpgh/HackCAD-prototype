---
id: R-WOOD-006
title: Mortise and tenon, dowels and pocket holes
status: active
version: 0.2.0
rev: 0
page: REQ.WOOD
slot: reqs
order: 6
source: [F-WOOD-3.C1, F-WOOD-3.C2, F-WOOD-3.AC2, F-WOOD-3.AC4, F-WOOD-3.AC5]
constrained_by: [A-EVAL-1, A-KERN-1, M-FEAT-1]
design: [SCR-WOOD-03.E1, SCR-WOOD-03.E3, SCR-WOOD-03.E4]
requires: [R-WOOD-005]
hash: 066d7abd59d9
pins: [specification@0.19.16]
---

C1: A-EVAL-1 MUST make for a mortise and tenon a tenon on the end of the second part, centred on its thickness, by default one third of its thickness rounded to 1/16 in thick, 1 in long and with shoulders of 1/4 in all round, and cut the matching mortise in the first part.
C2: A-EVAL-1 MUST lengthen the second part by the tenon's length, so that the distance between its shoulders stays the same.
C3: A-EVAL-1 MUST make the mortise exactly as large as the tenon plus the fit gap, and as deep as the tenon is long.
C4: A-EVAL-1 MUST report two mortises that meet inside one part, naming both joints.
C5: A-EVAL-1 MUST drill for a dowel joint matching holes in both parts, by default 3/8 in wide, 1 in deep in each part, two of them 1 in from the edges and more at no more than 6 in apart.
C6: A-EVAL-1 MUST drill for pocket holes angled holes at 15° into the second part towards the first, by default two, 1 in from its edges and more at no more than 6 in apart, and add the pocket screws as bought parts.
C7: A-EVAL-1 MUST apply a joint to every similar pair on request, where the pairs have parts of the same stock and section that meet in the same way, as one undoable step.
C8: A-EVAL-1 MUST refuse a tenon or hole that leaves less than 1/8 in of wood in either part, and give the reason.
V1: The coffee table's frame gets eight equal joints and two mortises per leg, and each type leaves matching, non-overlapping parts.
