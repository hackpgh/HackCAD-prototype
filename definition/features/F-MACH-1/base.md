---
id: F-MACH-1
title: Metal stock library
status: active
version: 0.2.0
rev: 0
page: FEAT.MACH
slot: features
order: 1
source: [SRC-15#p8, SRC-15#p20, SRC-15#p50, SRC-16#p24]
requires: [F-WOOD-1]
hash: 4788e9105d4d
pins: [definition@0.12.3]
---

G1: Metal comes in fixed sizes, and a bracket drawn to a size nobody sells costs hours of extra machining.
C1: Must: the app has a library of metal stock in inch and metric sizes: flat bar, plate, round, square, tube and angle (MC-1).
C2: Must: a part made from a metal stock remembers its size and its alloy, for drawings and for cutting speeds later (MC-1).
AC1: A member finds flat bar 1/4 × 2 in and 6 × 50 mm, and starts a bracket from either (UC-1) (SRC-15#p8).
AC2: The part's alloy and stock size appear in its drawing without being typed again (UC-1) (SRC-16#p24, UC-15 step 1).
AC3: Each of the six shapes can be used in both unit systems (UC-1) (MC-1).
<!-- file: prose.md -->
**Problem.** Machinists start from what is on the rack: a bar, a plate, a tube. A model that starts from nothing often ends in a size that has to be milled down from something much larger.

**Change.** Metal stock is a shelf in the library, like lumber: flat bar, plate, round, square, tube and angle, in inch and metric sizes and in the common alloys. The member drags one in, sets its length, and works from there. The part knows what it is made of, which the drawing and the CNC job use later.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Start a bracket from a bar
---

**Actor:** a machinist. **Precondition:** a project is open.

**Goal:** design from metal that can be bought.

**Outcome:** a part with a stock size and an alloy.
