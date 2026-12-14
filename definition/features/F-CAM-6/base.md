---
id: F-CAM-6
title: Machine setup and air cut
status: active
version: 0.2.0
rev: 0
page: FEAT.CAM
slot: features
order: 6
source: [SRC-15#p10, SRC-15#p28, SRC-15#p56, SRC-15#p62, SRC-16#p27, SRC-19#p25, SRC-31]
requires: [F-CAM-5]
hash: 53a45c21c3ae
---

G1: A machine nobody has documented can be measured, tested without risk and shared with the space.
C1: A guided setup records travel, maximum feeds, spindle range, units, bit-change method, bitsetter and probe support (Should).
C2: A generated air-cut test (a square, a circle and a Z move, spindle off, raised 10 mm) confirms direction, scale and arcs (Should).
C3: A wrong direction or scale is corrected in the profile and tested again (Should).
C4: A confirmed profile can be saved for every member of the space (Should).
C5: A height map keeps a shallow cut even on a blank that is not flat, measured by a probe, or by a manual Z-touch routine when the machine has none (UF-63, Should).
AC1: A machine with a missing travel value cannot produce an air-cut test or a job, and the missing value is named (UC-1).
AC2: When the member reports that X moved the wrong way, the next air-cut test moves X the other way and its circle still runs in the right direction (UC-1).
AC3: A measured square far from its intended size is treated as a units mistake, not corrected by scaling (UC-1).
AC4: A profile saved to the space library is offered to other members in their next job (UC-1).
AC5: On a machine without a probe, height mapping walks the member through a manual Z-touch at each point of a 5 x 3 grid (SRC-19#p25, step 22) (UC-2).
<!-- file: prose.md -->
**Problem.** The space's Genmitsu and industrial CNC have no known travel or limits (SRC-15#p56, SRC-15#p62). Guessing them is dangerous. Copper-clad is never perfectly flat, so a shallow cut goes too deep in one corner and misses another (SRC-19#p25).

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
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Set up a machine with unknown specifications
---

**Actor:** Member or staff at an undocumented machine.

**Precondition:** The machine can be jogged and accepts G-code.

**Goal:** Get a profile that can be trusted.

**Outcome:** The profile holds measured limits, has passed an air-cut test and is shared with the space.
<!-- file: usecases/UC-2.md -->
---
id: UC-2
title: Level a shallow cut
---

**Actor:** Member about to mill a circuit board.

**Precondition:** A job with an isolation cut exists; the blank is fixed to the machine.

**Goal:** Keep the cut at an even depth.

**Outcome:** The isolation cut follows the measured surface.
