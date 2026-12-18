**Requirement.** A closed profile is pushed along a path of connected lines, arcs or splines of a sketch; edges of a body cannot be picked as the path yet (as built, #30). It turns with the path or, with Keep upright, keeps its direction. Sharp corners of the path are mitred. With Follow face the path is laid like a sticker onto a flat face and the flat or round faces that join it smoothly, and the profile stays on the surface all the way round, as for the trim on the toaster. A round profile needs only a diameter. If the path bends too tightly for the profile, or leaves the face, the place is shown and nothing is built. New body, Join, Cut and Intersect work as for Extrude. As built (#30) Follow face is in the project file and the core; the Sweep panel does not offer it yet.

**Rationale.** A flat sketch cannot run round a corner, which is why the tutorial needs Follow face (SRC-24#p10, SRC-18#p33).

**Verification.** A tube by formula, the bead by distance measurements.
