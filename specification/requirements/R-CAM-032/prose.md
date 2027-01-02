**Requirement.** A sculpted shape seen from above becomes a relief without being modelled again.

- The toolpath engine must make a depth map from a body or an imported mesh by measuring its highest surface along a chosen direction on a grid of 0.1 mm by default, and a coarser one for a large model, which it tells.
- The toolpath engine must scale the depth to the chosen maximum while the proportions in width and height are kept, and must offer true scale.
- The toolpath engine must work with a mesh that has holes or flipped faces, and must treat places without a surface as the base.
- The toolpath engine must report surfaces hidden under an overhang as "not carved", with their share of the area.
- The toolpath engine must be able to save the depth map as a 16-bit PNG.
- The toolpath engine must keep a relief as it is when its model changes, and must refuse a model that is flat from the chosen side.

**Rationale.** Members sculpt in Blender (SRC-15#p55), and those meshes are often not closed. The 0.1 mm grid is the resolution in the performance target (SRC-15#p56).

**Verification.** GoogleTest compares with exact heights. A half sphere gives a map whose heights match the sphere.
