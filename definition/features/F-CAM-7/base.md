---
id: F-CAM-7
title: Relief from depth maps
status: active
version: 0.2.0
rev: 0
page: FEAT.CAM
slot: features
order: 7
source: [SRC-15#p9, SRC-15#p34, SRC-15#p43, SRC-15#p55, SRC-15#p56, SRC-15#p57, SRC-16#p25]
requires: [F-CAM-4]
hash: 01380eb85657
---

G1: A member can carve a picture, or a sculpted model, as a relief.
C1: A grayscale image becomes a height field with a width, maximum depth, base thickness, choice of which shade is high, and smoothing (CM-3, Must).
C2: A depth map can be made from any HackCAD model or imported mesh (CM-3, Must).
C3: The relief is a body: it can be trimmed by a sketch, combined with a pocket, or placed on a curved panel (SRC-15#p55, Must).
C4: A relief is roughed with a flat bit and finished with a ball or tapered ball nose (CM-4, Must).
C5: Detail finer than the finishing bit can reach is shown before any cutting (SRC-16#p25, Must).
AC1: A 16-bit image gives a smooth relief at the chosen width and depth, and swapping the high shade turns it inside out (UC-1).
AC2: A Blender sculpt imported as a mesh can be carved without remodelling it (UC-2).
AC3: A 300 x 300 mm relief at 0.1 mm resolution calculates in under 60 s, in the background, and can be cancelled (SRC-15#p56) (UC-1).
AC4: Places the finishing bit cannot reach are marked on the preview, and a smaller bit is offered (UC-1).
N1: Relief carving is the third item to be cut if time runs short (SRC-29#p9).
<!-- file: prose.md -->
**Problem.** Reliefs take hours of machine time, and members only learn afterwards that the bit was too big for the detail (SRC-15#p55).

**Change.** An image or a sculpted model becomes a relief body. HackCAD proposes a roughing and a finishing cut, shows the result at the bit's true resolution, and marks what will be lost.

**What it covers.**

- A grayscale image becomes a height field with a width, maximum depth, base thickness, choice of which shade is high, and smoothing (CM-3, Must).
- A depth map can be made from any HackCAD model or imported mesh (CM-3, Must).
- The relief is a body: it can be trimmed by a sketch, combined with a pocket, or placed on a curved panel (SRC-15#p55, Must).
- A relief is roughed with a flat bit and finished with a ball or tapered ball nose (CM-4, Must).
- Detail finer than the finishing bit can reach is shown before any cutting (SRC-16#p25, Must).

**Done when.**

- A 16-bit image gives a smooth relief at the chosen width and depth, and swapping the high shade turns it inside out (UC-1).
- A Blender sculpt imported as a mesh can be carved without remodelling it (UC-2).
- A 300 x 300 mm relief at 0.1 mm resolution calculates in under 60 s, in the background, and can be cancelled (SRC-15#p56) (UC-1).
- Places the finishing bit cannot reach are marked on the preview, and a smaller bit is offered (UC-1).

**Note.** Relief carving is the third item to be cut if time runs short (SRC-29#p9).
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Carve a relief from a picture
---

**Actor:** Member with a grayscale image.

**Precondition:** A job or a blank exists.

**Goal:** Turn the image into a carving.

**Outcome:** Roughing and finishing cuts exist and the member has seen the carved result and lost detail.
<!-- file: usecases/UC-2.md -->
---
id: UC-2
title: Carve a sculpted model
---

**Actor:** Member with a mesh from Blender.

**Precondition:** The mesh is imported as a reference.

**Goal:** Carve an organic shape.

**Outcome:** A depth map made from the mesh drives the same relief cuts.
