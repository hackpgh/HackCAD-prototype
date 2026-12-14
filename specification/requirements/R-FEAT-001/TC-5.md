---
id: TC-5
title: Leaning and cut round faces
verifies: [C7]
---

GoogleTest, `kernel_mesh.tolerances_hold_for_other_sizes_and_shapes`.

**Given** a Ø20 cylinder that leans by 45°, with an angle of 10°, and a Ø20 pipe joined with a Ø12 pipe that crosses it, with an angle of 15°.

**When** both are meshed with a chord tolerance of 0.05 mm.

**Then** both meshes are closed, no two neighbouring facets of a face differ by more than the angle, and every normal points outwards.
