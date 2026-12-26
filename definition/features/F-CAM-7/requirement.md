---
id: F-CAM-7
title: Relief from depth maps
status: active
version: 0.11.2
rev: 4
page: FEAT.CAM
slot: features
order: 7
source: [SRC-15#p9, SRC-15#p34, SRC-15#p43, SRC-15#p55, SRC-15#p56, SRC-15#p57, SRC-16#p25]
requires: [F-CAM-4]
hash: 789cc2a4f49c
refs: [UC-1, UC-2]
pins: [definition@0.12.1]
---

G1: A member can carve a picture, or a sculpted model, as a relief.
C1: A grayscale image becomes a height field with a width, maximum depth, base thickness, choice of which shade is high, and smoothing (CM-3, Must).
C2: A depth map can be made from any HackCAD model or imported mesh (CM-3, Must).
C3: The relief is a body: it can be trimmed by a sketch, combined with a pocket, or placed on a curved panel (SRC-15#p55, Must).
C4: A relief is roughed with a flat bit and finished with a ball or tapered ball nose (CM-4, Must).
C5: Detail finer than the finishing bit can reach is shown before any cutting (SRC-16#p25, Must).
AC1: A 16-bit image gives a relief at the chosen width and depth whose height steps between neighbouring samples are no larger than 1/1000 of the depth, and swapping the high shade turns it inside out (UC-1).
AC2: A Blender sculpt imported as a mesh can be carved without remodelling it (UC-2).
AC3: A 300 x 300 mm relief at 0.1 mm resolution calculates in under 60 s, in the background, and can be cancelled (SRC-15#p56) (UC-1).
AC4: Places the finishing bit cannot reach are marked on the preview, and a smaller bit is offered (UC-1).
N1: Relief carving is the third item to be cut if time runs short (SRC-29#p9).
