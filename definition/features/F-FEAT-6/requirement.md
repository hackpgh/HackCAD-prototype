---
id: F-FEAT-6
title: Patterns, mirror, multi-body
status: active
version: 0.2.0
rev: 0
page: FEAT.FEAT
slot: features
order: 6
requires: [F-FEAT-2, F-HIST-2, F-PRM-1]
source: [SRC-15#p16, SRC-15#p24, SRC-15#p26, SRC-18#p25, SRC-25#p6, SRC-25#p11, SRC-27#p9, SRC-27#p17]
hash: 4f348d92259b
pins: [definition@0.4.4]
---

G1: A member draws something once and repeats, mirrors or combines it, and the copies follow the original.
C1: Steps or bodies can be repeated in a line in one or two directions, around a circle, or along a path, with counts and spacings that take parameters (Must, FT-3).
C2: A step or body can be mirrored about a plane, including the middle plane of another part, and stays linked to the original by default (Must, FT-3).
C3: A part can hold several bodies; bodies can be joined, cut or intersected with each other (Must, FT-3).
C4: A mirror is always a plain mirror image; turning a mirrored motor end into an idler end is a separate action that replaces the motor holes by a tension slot (Must, UF-13).
C5: Help for mirror says that it makes a matching copy on the other side (Could, UF-35).
AC1: Repeating the 42 mm cell plate_x = 3 by plate_y = 2 times with spacing grid and merging gives one 126 × 84 mm body (UC-1) (SRC-25#p6, step 5).
AC2: Spacing one divider "fit evenly" splits the bin into two equal compartments; with dividers = 0 there is none and the step does not fail (UC-1) (SRC-25#p11, step 10).
AC3: Mirroring the motor end plate about the rail's middle plane puts a matching plate at the far end; when rail_len changes, the copy moves with it (UC-2) (SRC-27#p9, step 8).
AC4: Making the copy an idler end changes only the copy: it gets a tension slot 10 mm long and the motor end stays as it was (UC-3) (SRC-27#p9, step 8).
AC5: Changing the original changes every linked copy (UC-1, UC-2).
AC6: Joining the camera table to the gear leaves one body (UC-4) (SRC-27#p17, step 16).
