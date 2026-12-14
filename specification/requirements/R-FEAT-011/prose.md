**Requirement.** A chamfer bevels edges in the same groups as a fillet. It is set by one equal distance, by two distances, or by a distance and an angle. Distances are measured along the faces from the edge; the angle is measured from the face that carries the distance and lies between 0° and 90°. Flip side exchanges the two faces, and along a chain the same side always comes first. Switching between Fillet and Chamfer keeps the picked edges and groups.

**Rationale.** Distance and angle set a slope that prints without supports directly (SRC-25#p10). A consistent side along a chain avoids a bevel that jumps from face to face.

**Verification.** Section area and slope.
