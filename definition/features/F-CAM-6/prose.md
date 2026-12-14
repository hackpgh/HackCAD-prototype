**Problem.** Some machines, such as the space's older industrial CNC, have no known travel or limits (SRC-15#p56, SRC-15#p62). Guessing them is dangerous. Copper-clad is never perfectly flat, so a shallow cut goes too deep in one corner and misses another (SRC-19#p25).

**Change.** A guided setup asks for measured values, writes a harmless test file, and turns what the member saw into corrections. Uneven blanks are measured on a grid before cutting.

**What it covers.**

- A guided setup records travel, maximum feeds, spindle range, units, bit-change method, bitsetter and probe support (Should).
- A generated air-cut test (a square, a circle and a Z move, spindle off, raised 10 mm) confirms direction, scale and arcs (Should).
- A wrong direction or scale is corrected in the profile and tested again (Should).
- A confirmed profile can be saved for every member of the space (Should).
- A height map keeps a shallow cut even on a blank that is not flat, measured by a probe, or by a manual Z-touch routine when the machine has none (UF-63, Should).

**Done when.**

- A machine with a missing travel value cannot produce an air-cut test or a job, and the missing value is named (UC-1).
- When the member reports that X moved the wrong way, the next air-cut test moves X the other way and its circle still runs in the right direction (UC-1).
- A measured square far from its intended size is treated as a units mistake, not corrected by scaling (UC-1).
- A profile saved to the space library is offered to other members in their next job (UC-1).
- On a machine without a probe, height mapping walks the member through a manual Z-touch at each point of a 5 x 3 grid (SRC-19#p25, step 22) (UC-2).
