---
id: R-CAM-032
title: Depth map from a model or mesh
status: active
version: 0.2.0
rev: 0
page: REQ.CAM
slot: reqs
order: 32
source: [F-CAM-7.AC2, F-CAM-7.C2]
constrained_by: [A-CAM-1, A-KERN-1, A-XCH-1]
design: [DLG-CAM-05.E1]
requires: [R-CAM-031]
hash: 735779c40e05
pins: [specification@0.21.4]
---

C1: A-CAM-1 MUST make a depth map from a body or an imported mesh by measuring its highest surface along a chosen direction on a grid of 0.1 mm by default.
C2: A-CAM-1 MUST scale the depth to the chosen maximum while the proportions in width and height are kept.
C3: A-CAM-1 MUST offer true scale.
C4: A-CAM-1 MUST work with a mesh that has holes or flipped faces.
C5: A-CAM-1 MUST treat places without a surface as the base.
C6: A-CAM-1 MUST report surfaces hidden under an overhang as "not carved", with their share of the area.
C7: A-CAM-1 MUST be able to save the depth map as a 16-bit PNG.
V1: A half sphere gives a map whose heights match the sphere.
<!-- file: TC-1.md -->
---
id: TC-1
title: Half sphere
verifies: [C1, C2, C3]
---

**Runner.** GoogleTest (core)

**Given** a half sphere of radius 20 mm on a plate.

**When** a map is made from above at true scale and then at 10 mm.

**Then** the height 10 mm from the centre is 17.321 mm within 0.02, and then 8.660 mm.
<!-- file: TC-2.md -->
---
id: TC-2
title: A poor mesh
verifies: [C4, C5, C6]
---

**Runner.** GoogleTest (core)

**Given** a half-sphere mesh with one triangle missing and ten flipped, and a mushroom shape.

**When** maps are made.

**Then** the first gives a map that differs only at the gap; the second reports the hidden part under the cap.
<!-- file: TC-3.md -->
---
id: TC-3
title: Save and reuse
verifies: [C7]
---

**Runner.** GoogleTest (core)

**Given** the map of TC-1.

**When** it is saved as PNG and imported with the same size.

**Then** the two reliefs agree within 0.01 mm.
<!-- file: prose.md -->
**Requirement.** A sculpted shape seen from above becomes a relief without being modelled again.

- The toolpath engine must make a depth map from a body or an imported mesh by measuring its highest surface along a chosen direction on a grid of 0.1 mm by default.
- The toolpath engine must scale the depth to the chosen maximum while the proportions in width and height are kept, and must offer true scale.
- The toolpath engine must work with a mesh that has holes or flipped faces, and must treat places without a surface as the base.
- The toolpath engine must report surfaces hidden under an overhang as "not carved", with their share of the area.
- The toolpath engine must be able to save the depth map as a 16-bit PNG.

**Rationale.** Members sculpt in Blender (SRC-15#p55), and those meshes are often not closed. The 0.1 mm grid is the resolution in the performance target (SRC-15#p56).

**Verification.** GoogleTest compares with exact heights. A half sphere gives a map whose heights match the sphere.
