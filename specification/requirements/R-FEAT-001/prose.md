**Requirement.** The kernel adapter turns a flat closed outline, which may have holes, into a solid by moving it along a direction. An open outline, one that crosses itself, or a distance of 0.001 mm or less (assumed) gives an error instead of a shape. For the screen it makes a triangle mesh and edge lines that stay within a chosen distance and angle of the true surface, and it says for every triangle and line which face or edge it belongs to, so that hovering and clicking work. It also measures volume, area, bounding box and counts, which the tests rely on. No Open CASCADE type is visible outside the adapter.

**Rationale.** This is the first geometry in the project and proves the chain from core to screen (SRC-29#p2). Hiding the kernel behind the adapter allows it to be replaced later (SRC-17#p3).

**Verification.** A box, a plate with a hole and faulty outlines are tested on macOS, Linux and Windows.
