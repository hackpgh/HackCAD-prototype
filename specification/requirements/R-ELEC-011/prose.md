**Requirement.** Board to 3D turns a board into a part of the project: one solid for the board with its holes, and one body for each component at its real height, on the right side.

This works the same for every kind of board: drawn here, linked from KiCad, a proto board, or a reference board described by measurements. All of them are first put in one common form (outline, thickness, holes, components with height, ports and whether they run warm). Enclosures use that same form. For now it is made of a board that is drawn here and of one that is typed by its size and mounting holes; proto boards and boards from KiCad join when they are built.

A component uses its library model, or a box of its size. If its height is not known, it becomes a flat box of 1 mm and is listed so that the member can type the height. After the board is edited, its solid follows, and joints, sketches and openings on its holes and ports stay attached.

**Rationale.** The case is designed around these bodies, so every opening comes from real parts (SRC-19#p11). One common form means the enclosure tools are written once. The 1 mm height is assumed. The source's handheld has 17 bodies, which depends on its library parts; the test uses the smaller night light.

**Verification.** Core tests check volumes, body counts and naming after an edit; a shell test types a missing height.
