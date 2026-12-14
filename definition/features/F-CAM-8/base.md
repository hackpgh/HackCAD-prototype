---
id: F-CAM-8
title: PCB isolation milling
status: active
version: 0.2.0
rev: 0
page: FEAT.CAM
slot: features
order: 8
source: [SRC-15#p7, SRC-15#p10, SRC-15#p20, SRC-16#p26, SRC-19#p25, SRC-21#p14, SRC-31]
requires: [F-CAM-5]
hash: 2975dec82cf3
---

G1: A member can mill a one- or two-sided circuit board on the space's desktop CNC without planning the cuts.
C1: Isolation, drilling and outline cuts are made from copper layers, with imported SVG or DXF layers accepted as a fallback (EL-3, Must).
C2: Isolation width follows from the V-bit, its depth, the number of passes and their overlap (SRC-16#p26, Must).
C3: Each hole size has its own drilling pass, and the board outline is cut last with tabs (SRC-21#p14, step 12, Must).
C4: A double-sided board uses a flipped setup with registration pins (EL-3, Must).
C5: One action turns a board designed in HackCAD into a ready job that follows later edits to the board (SRC-16#p26, Must).
C6: Gaps too narrow for the bit are marked on the board, and traces of different nets that touch stop the job from being posted (SRC-16#p26, SRC-15#p32, Must).
AC1: The night-light board gives four operations in this order: isolation, 0.9 mm drills, 1.0 mm drills, outline (SRC-21#p14, step 12) (UC-1).
AC2: The double-sided handheld board gives two setups with registration pins that simulate with 0 warnings and post one file per side on the Genmitsu once its profile is complete (SRC-19#p25, step 22; SRC-31) (UC-2).
AC3: A gap narrower than the bit's cut is marked on the board with both widths, and a finer bit is offered (UC-1).
AC4: Moving a trace after the job is made updates the isolation cut and requires a new simulation (UC-1).
AC5: The same board imported as SVG or DXF copper layers gives the same cuts (UC-3).
<!-- file: prose.md -->
**Problem.** Milling a board needs isolation, drilling, a flip and an outline in the right order and register. One missed gap leaves a short (SRC-16#p26).

**Change.** One action makes the whole sequence from the board itself. HackCAD keeps the outline for last so the board stays held, marks gaps the bit cannot cut, and keeps the job linked to the board.

**What it covers.**

- Isolation, drilling and outline cuts are made from copper layers, with imported SVG or DXF layers accepted as a fallback (EL-3, Must).
- Isolation width follows from the V-bit, its depth, the number of passes and their overlap (SRC-16#p26, Must).
- Each hole size has its own drilling pass, and the board outline is cut last with tabs (SRC-21#p14, step 12, Must).
- A double-sided board uses a flipped setup with registration pins (EL-3, Must).
- One action turns a board designed in HackCAD into a ready job that follows later edits to the board (SRC-16#p26, Must).
- Gaps too narrow for the bit are marked on the board, and traces of different nets that touch stop the job from being posted (SRC-16#p26, SRC-15#p32, Must).

**Done when.**

- The night-light board gives four operations in this order: isolation, 0.9 mm drills, 1.0 mm drills, outline (SRC-21#p14, step 12) (UC-1).
- The double-sided handheld board gives two setups with registration pins that simulate with 0 warnings and post one file per side on the Genmitsu once its profile is complete (SRC-19#p25, step 22; SRC-31) (UC-2).
- A gap narrower than the bit's cut is marked on the board with both widths, and a finer bit is offered (UC-1).
- Moving a trace after the job is made updates the isolation cut and requires a new simulation (UC-1).
- The same board imported as SVG or DXF copper layers gives the same cuts (UC-3).
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Mill a single-sided board
---

**Actor:** Member with a finished board design.

**Precondition:** The board has copper, holes and an outline.

**Goal:** Get a board-milling job in one action.

**Outcome:** Isolation, drill and outline cuts exist and simulate cleanly.
<!-- file: usecases/UC-2.md -->
---
id: UC-2
title: Mill a double-sided board
---

**Actor:** Member with copper on both sides.

**Precondition:** The board has two copper layers.

**Goal:** Keep both sides in register.

**Outcome:** Two setups share pins, with one file per side.
<!-- file: usecases/UC-3.md -->
---
id: UC-3
title: Mill a board from another program
---

**Actor:** Member with copper layers as SVG or DXF.

**Precondition:** Layer files for copper, holes and outline exist.

**Goal:** Mill a board not designed in HackCAD.

**Outcome:** The same job is made from the imported layers.
