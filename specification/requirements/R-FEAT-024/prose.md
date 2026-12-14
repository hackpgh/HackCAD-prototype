**Requirement.** With Socket, Extrude cuts a pocket that has the shape of another part, at the place where that part is. The member picks the part, the depth and the fit. The pocket follows the part's outer outline, larger on all sides by the fit; holes inside the outline, such as those of a hollow rail, are left out unless they are wanted. If the part is moved or exchanged, the pocket follows. Milled pockets get corners with at least the radius of the tool. A part that does not reach the face, or a pocket that leaves less than 0.4 mm of wall (assumed), is refused with the place.

**Rationale.** Tracing a V-slot rail by hand takes many dimensions and is wrong as soon as the rail changes (SRC-27#p7).

**Verification.** Distances between rail and pocket.
