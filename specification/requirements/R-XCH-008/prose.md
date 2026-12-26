**Requirement.** STL, OBJ and 3MF meshes of up to 2 million triangles (limit assumed) come in as reference bodies. STL and OBJ files do not say which units they use, so the app asks, suggests millimetres and shows the resulting size. A reference is grey and 40 % opaque with a lock icon. It can be moved, hidden and removed, but not cut, joined or filleted; trying gives a reason. Sketches and features can snap to its points (assumed, so that parts can be fitted to it). It is stored in the project, and never exported or listed as something to make, unless the member picks it and exports it alone.

**Rationale.** Members sculpt in Blender and need precise parts that fit the sculpture (SRC-15#p2).

**Verification.** GoogleTest and Qt Test with small meshes.
