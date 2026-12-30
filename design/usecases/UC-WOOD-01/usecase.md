---
id: UC-WOOD-01
title: From stock to a tested bookshelf
status: active
version: 0.17.3
rev: 2
maturity: draft
area: WOOD
persona: all
serves: [F-WOOD-1, F-WOOD-2, F-WOOD-3, F-WOOD-8]
realizes: [F-WOOD-1.UC-1, F-WOOD-2.UC-1, F-WOOD-3.UC-1, F-WOOD-3.UC-2, F-WOOD-8.UC-1, F-WOOD-8.UC-2]
satisfies: [F-WOOD-1.AC1, F-WOOD-1.AC2, F-WOOD-1.AC3, F-WOOD-1.AC5, F-WOOD-1.AC6, F-WOOD-2.AC1, F-WOOD-2.AC2, F-WOOD-2.AC4, F-WOOD-3.AC1, F-WOOD-3.AC3, F-WOOD-3.AC4, F-WOOD-3.AC5, F-WOOD-8.AC1, F-WOOD-8.AC2, F-WOOD-8.AC3, F-WOOD-8.AC4]
screens: [SCR-WOOD-01, SCR-WOOD-02, SCR-WOOD-03, SCR-WOOD-04]
flow: FL-WOOD-01
source: [SRC-15#p9, SRC-15#p11, SRC-16#p20]
hash: 47ae04fb23d1
pins: [definition@0.12.4, design@0.17.4]
refs: [SCR-WOOD-01, SCR-WOOD-02, SCR-WOOD-03, SCR-WOOD-04, UC-11]
---

G1: Build from real stock, with joints that fit (SRC-15#p9 UC-11, first half).
P1: A Woodworking project is open.
T1: The member opens the Sheet goods shelf.
S1: On SCR-WOOD-01 the member clicks Use this stock on 3/4 in plywood.
S2: On SCR-WOOD-02 the member cuts two sides and a shelf, typing sizes and choosing the grain.
S3: The member places the shelf between the sides, selects a side and the shelf, and opens SCR-WOOD-03.
S4: The member chooses Dado; both parts change in the preview; the member presses Enter.
S5: The member opens Test fit, which has already run; SCR-WOOD-04 reads "All joints fit".
S6: The member plays the build order in the exploded view.
X1: S2 — the part is larger than the sheet → red outline with the sheet's size; the part is not made
X2: S4 — the two parts do not meet → both are outlined in amber and the panel says how far apart they are
X3: S5 — a gap or overlap is found → an outline with its size, amber for a gap, red and hatched for an overlap; Fix fit closes it, or the member edits the part
X4: S1 — the sheet at hand measures otherwise → the member saves the measured size on SCR-WOOD-01, and Reset to library takes it back
O1: Parts with stock, grain and joints, and a build order, ready for the cut list.
