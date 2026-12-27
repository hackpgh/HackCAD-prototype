---
id: F-WOOD-4
title: Cabinet, drawers, glue-up, mill-to
status: active
version: 0.2.0
rev: 0
page: FEAT.WOOD
slot: features
order: 4
source: [SRC-15#p22, SRC-15#p23, SRC-15#p27, SRC-23#p6, SRC-23#p7, SRC-26#p11]
requires: [F-WOOD-3]
hash: 824a5211d9c3
---

G1: A cabinet with drawers is a dozen panels whose sizes depend on each other; working them out by hand takes hours and mistakes.
C1: Should: a cabinet is made from its outside size and the project's stock, with its joints (TU-9).
C2: Must: after it is made, its panels are listed and each can be changed on its own (UF-02).
C3: Should: drawers are fitted to an opening from a count, a height scheme and the chosen slides (TU-9).
C4: Should: drawer choices are shown as pictures, with the opening and its gaps in section (UF-03).
C5: Should: a wide panel is made from narrower boards, with the growth rings alternating and a line explaining why (TU-9, UF-51).
AC1: A cabinet of 21 × 26 × 27 in gives five panels with dadoes as wide as the plywood's real thickness (UC-1) (SRC-23#p6, step 5).
AC2: Each of the five panels can be found and edited from one list, and is highlighted when pointed at (UC-1) (SRC-23#p6, step 5; UF-02).
AC3: Three graduated drawers with the smallest on top fill the opening, and each box is exactly the opening less the 1/2 in gap on both sides (UC-2) (SRC-23#p7, step 6).
AC4: A 44 × 22 in top from boards about 5 1/2 in wide has four boards, each listed for cutting (UC-3) (SRC-26#p11, step 10).
AC5: Changing the cabinet's width changes panels, drawers and fronts together (UC-1, UC-2).
<!-- file: prose.md -->
**Problem.** Five panels, three boxes of five parts each, three fronts, and every size depends on the plywood's thickness and the slides' gap. That is where hand-drawn cabinets fail.

**Change.** The member gives a cabinet's outside size and gets five panels with their joints. A list shows every panel, with a way to edit each one or its joint. Click the opening for drawers: say how many, choose even or graduated heights and the slides, and the boxes come out the right width. Wide tops are made from boards with their rings alternating, and the app says why. Everything follows when a size changes.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Build a cabinet from its outside size
---

**Actor:** a member building shop furniture. **Precondition:** the project has a sheet stock.

**Goal:** a cabinet that fits its place, without drawing panels.

**Outcome:** five joined panels, each of which can be changed on its own.
<!-- file: usecases/UC-2.md -->
---
id: UC-2
title: Fit drawers to the opening
---

**Actor:** the same member. **Precondition:** a cabinet with an open front.

**Goal:** drawers that run on the slides they bought.

**Outcome:** boxes, fronts and slides sized to the opening.
<!-- file: usecases/UC-3.md -->
---
id: UC-3
title: Make a wide top from boards
---

**Actor:** a furniture maker. **Precondition:** a lumber stock is chosen.

**Goal:** a top wider than any board, that stays flat.

**Outcome:** a panel made of listed boards, with alternating rings.
