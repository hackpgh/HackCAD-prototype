**Requirement.** A flat face, a sketch or a drawing sheet exports as ASCII DXF, in the 2000 form (the default, assumed) or the older R12. Sizes are in millimetres at true scale, and the header says so. Lines, arcs and circles stay what they are. Splines and ellipses are kept in the 2000 form; in R12, or if chosen, they become short straight pieces within 0.01 mm (assumed). Each operation is on its own layer, with its name and colour from the export profile. A face is laid flat as seen from outside, with its lower left corner at the origin (assumed). Construction lines and references are not exported.

**Rationale.** True arcs give a smooth cut, and a wrong or missing unit is the classic cause of parts cut 25.4 times too large (SRC-15#p52).

**Verification.** GoogleTest, and an independent DXF reader in CI.
