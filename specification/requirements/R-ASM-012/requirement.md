---
id: R-ASM-012
title: Placed, partly placed and free
status: active
version: pending
rev: 1
page: REQ.ASM
slot: reqs
order: 12
source: [F-ASM-4.AC3, F-ASM-4.AC4, F-ASM-4.C2]
constrained_by: [A-ASM-1, A-REND-1]
design: [SCR-ASM-04.E4, SCR-ASM-01.E8, SCR-ASM-04.A1, UXR-ASM-001.C1, UXR-ASM-001.C2]
requires: [R-ASM-011]
hash: 435f59e292fe
pins: [specification@0.21.4]
refs: [A-API-1, A-ASM-1, A-REND-1, A-UI-1]
---

C1: A-ASM-1 MUST report each part as Placed with no free movement left, Free with all of them, and otherwise Partly placed with the list of directions that are free, all against the part that stays still; of a group of parts that hang together but not on that part, one is Free and the others are reported against it.
C2: A-REND-1 MUST draw placed parts solid, partly placed parts with an arrow for each free direction, and free parts with a dashed outline and the tag "free".
C3: A-UI-1 MUST show the totals as "6 placed · 2 free", with "· 1 partly placed" when there are any, and without a state that no part has, and update them after each change.
C4: A-ASM-1 MUST move a dragged part only in its free directions.
C5: A-ASM-1 MUST NOT move a placed part.
C6: A-API-1 MUST give the state and the free directions to other components, so that automatic layout can respect them.
V1: The three states can be told apart in a black-and-white screenshot.
