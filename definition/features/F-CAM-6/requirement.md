---
id: F-CAM-6
title: Machine setup and air cut
status: active
version: 0.3.0
rev: 1
page: FEAT.CAM
slot: features
order: 6
source: [SRC-15#p10, SRC-15#p28, SRC-15#p56, SRC-15#p62, SRC-16#p27, SRC-19#p25, SRC-31]
requires: [F-CAM-5]
hash: 64656a06034d
refs: [UC-1, UC-2]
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
