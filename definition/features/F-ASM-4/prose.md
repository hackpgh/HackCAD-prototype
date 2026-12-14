**Problem.** Sketches can be constrained, but parts could only be dropped and dragged (SRC-28#p19). A screen must stay in line with its opening while other parts are rearranged.

**Change.** Whole parts take the same constraints as sketches. Three visible states tell the member, and later the automatic layout, what is fixed and what may still move.

**What it covers.**

- Parts can be centred on, concentric with, at a distance from, aligned with, equally spaced, symmetric, at an angle to, or locked (UF-105, Must).
- Every part is Placed, Partly placed or Free, and the state is always visible and counted (UF-105, Must).
- A contradiction is explained in the same words as in a sketch, and nothing moves (SRC-28#p19, Must).

**Done when.**

- Centring the display on the case's screen opening keeps it centred after the opening moves (SRC-28#p19) (UC-1).
- Four buttons given equal spacing follow one spacing value (SRC-28#p19) (UC-1).
- A layout with six placed and two free parts reads "6 placed · 2 free", and the free parts are told apart without relying on colour (SRC-28#p19) (UC-2).
- A partly placed part can be dragged only in the directions it is still free to move (UC-2).
- Adding a distance that contradicts an existing one is refused with both named, and no part moves (UC-1).
