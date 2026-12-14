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
- The double-sided handheld board gives two setups with registration pins that simulate with 0 warnings and post one file per side on a machine whose profile is Ready and that can change tools during a job (SRC-19#p25, step 22) (UC-2).
- A gap narrower than the bit's cut is marked on the board with both widths, and a finer bit is offered (UC-1).
- Moving a trace after the job is made updates the isolation cut and requires a new simulation (UC-1).
- The same board imported as SVG or DXF copper layers gives the same cuts (UC-3).
