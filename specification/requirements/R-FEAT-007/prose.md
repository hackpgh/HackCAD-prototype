**Requirement.** A loft blends two or more closed profiles on different planes into one solid, in the order of the list. Each profile appears exactly in the result. HackCAD chooses matching points so that the shape does not twist; the member cannot move them yet (as built, #30). Optional guide curves shape the sides and must touch every profile. Two neighbouring profiles in one plane, a guide that misses, or a shape that crosses itself are refused. The list can be reordered from the keyboard (Alt+Up and Alt+Down). As built (#30) guide curves are in the project file and the core; the Loft panel does not offer them yet. New body, Join, Cut and Intersect work as for Extrude.

**Rationale.** Adapters and ergonomic shapes need it (SRC-18#p23).

**Verification.** End faces, closedness and volume limits.
