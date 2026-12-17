---
id: R-SKT-019
title: Only the rules that fit the selection are offered
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 19
source: [F-SKT-3.C6, F-SKT-3.AC4]
constrained_by: [A-SOLV-1, A-UI-1]
requires: [R-SKT-001, R-SKT-010]
design: [DLG-SKETCH-02, UXR-SKETCH-002]
hash: 0b34d09891f0
pins: [specification@0.10.15]
---

C1: A-SOLV-1 MUST return, for a selection, exactly the constraint types that accept it: coincident for 2 points or a point and a line; horizontal and vertical for a line or 2 points; parallel, perpendicular and collinear for 2 lines; tangent for a line and an arc or circle, or 2 arcs or circles; equal for 2 or more lines, or 2 or more arcs or circles; symmetric for 2 points or like items and then a line; midpoint for a point and a line; concentric for 2 arcs or circles; on curve for a point and a curve; lock for a point or the whole sketch; construction for anything.
C2: A-SOLV-1 MUST leave out of the list a constraint that is already in force on the selection.
C3: A-SOLV-1 MUST order the list by how close the geometry already is to meeting each constraint, closest first.
C4: A-UI-1 MUST open the list at the pointer when Space is pressed with sketch geometry selected, and apply the chosen constraint on a click or Enter.
C5: A-UI-1 MUST apply a constraint directly on Shift plus its key: C coincident, H horizontal, V vertical, P parallel, L perpendicular, T tangent, E equal, S symmetric, M midpoint, O concentric, K lock and X construction.
C6: A-UI-1 MUST show in the Constrain menu a constraint that does not fit in grey, with what to select for it.
C7: A-UI-1 MUST say in the hint bar what to select when a constraint's key is pressed with a selection it does not accept, and change nothing.
V1: The offered list is compared with the table for each combination of up to three items.
