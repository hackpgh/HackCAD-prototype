**Requirement.** Turning, moving and zooming a model of 500,000 triangles runs at 60 frames per second on the hardware floor. For larger models the renderer swaps parts that look small on screen for lighter versions, so that it never draws more than 500,000 triangles while the view is moving. When the view stops, the full detail comes back within half a second. A light version keeps the outline: no edge moves by more than one pixel on screen.

**Rationale.** A view that stutters makes every tool feel broken, and large assemblies are a Must (SRC-15#p57, SRC-15#p62). The sources give the frame rate, the 500,000 triangles and lighter meshes beyond that. The half second, the one-pixel limit and the way of measuring are assumed.

**Verification.** A scripted camera move measures frame times on the floor machine. Automatic tests count drawn triangles and check that detail returns.
