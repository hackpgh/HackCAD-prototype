**Problem.** Reliefs take hours of machine time, and members only learn afterwards that the bit was too big for the detail (SRC-15#p55).

**Change.** An image or a sculpted model becomes a relief body. HackCAD proposes a roughing and a finishing cut, shows the result at the bit's true resolution, and marks what will be lost.

**What it covers.**

- A grayscale image becomes a height field with a width, maximum depth, base thickness, choice of which shade is high, and smoothing (CM-3, Must).
- A depth map can be made from any HackCAD model or imported mesh (CM-3, Must).
- The relief is a body: it can be trimmed by a sketch, combined with a pocket, or placed on a curved panel (SRC-15#p55, Must).
- A relief is roughed with a flat bit and finished with a ball or tapered ball nose (CM-4, Must).
- Detail finer than the finishing bit can reach is shown before any cutting (SRC-16#p25, Must).

**Done when.**

- A 16-bit image gives a relief with the chosen width and maximum depth, with no step between neighbouring pixels larger than one grey level of the image, and swapping the high shade turns it inside out (UC-1).
- A Blender sculpt imported as a mesh can be carved without remodelling it (UC-2).
- A 300 x 300 mm relief at 0.1 mm resolution calculates in under 60 s, in the background, and can be cancelled (SRC-15#p56) (UC-1).
- Places the finishing bit cannot reach are marked on the preview, and a smaller bit is offered (UC-1).

**Note.** Relief carving is the third item to be cut if time runs short (SRC-29#p9).
