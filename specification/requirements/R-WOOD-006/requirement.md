---
id: R-WOOD-006
title: Mortise and tenon, dowels and pocket holes
status: active
version: pending
rev: 1
page: REQ.WOOD
slot: reqs
order: 6
source: [F-WOOD-3.C1, F-WOOD-3.C2, F-WOOD-3.AC2, F-WOOD-3.AC4, F-WOOD-3.AC5]
constrained_by: [A-EVAL-1, A-KERN-1, M-FEAT-1]
design: [SCR-WOOD-03.E1, SCR-WOOD-03.E3, SCR-WOOD-03.E4]
requires: [R-WOOD-005]
hash: 0dca1eb2d6c9
pins: [specification@0.20.9]
refs: [A-EVAL-1]
---

C1: A-EVAL-1 MUST make for a mortise and tenon a tenon on the end of the second part, centred on its thickness, by default one third of its thickness rounded to 1/16 in thick, 1 in long, or shorter where the first part is too thin for it, and with shoulders of 1/4 in all round, and cut the matching mortise in the first part.
C2: A-EVAL-1 MUST lengthen the second part by the tenon's length, so that the distance between its shoulders stays the same.
C3: A-EVAL-1 MUST make the mortise exactly as large as the tenon plus the fit gap, and as deep as the tenon is long.
C4: A-EVAL-1 MUST report two mortises that meet inside one part, naming both joints.
C5: A-EVAL-1 MUST drill for a dowel joint matching holes in both parts, by default 3/8 in wide, 1 in deep in each part, two of them 1 in from the edges, more at no more than 6 in apart, and one in the middle of an end too narrow for two.
C6: A-EVAL-1 MUST drill for pocket holes angled holes at 15° into the second part towards the first, spaced as dowels are, and add the screws of the joint as one bought body with a solid for each.
C7: A-EVAL-1 MUST apply a joint to every similar pair on request, where the pairs have parts of the same stock and section that meet in the same way, as one undoable step.
C8: A-EVAL-1 MUST refuse a tenon or hole that leaves less than 1/8 in of wood in either part, and give the reason.
C9: A-EVAL-1 MUST drill the pocket holes in the lower broad face of a level part, in the face towards the middle of the first part otherwise, and in the opposite face on request.
V1: The coffee table's frame gets eight equal joints and two mortises per leg, and each type leaves matching, non-overlapping parts.
