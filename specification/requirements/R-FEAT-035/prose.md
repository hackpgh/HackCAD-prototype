**Requirement.** A part can hold several bodies, each with its own name, material and visibility. Combine joins a body with others, cuts them from it, or keeps only what they share. The first body lends its name and material to the result. The others disappear unless "Keep the other bodies" is on, which is useful for cutting a part with a copy of its neighbour. Bodies that do not touch cannot be joined, and neither can those that touch only along an edge or in a point, because the result could not be printed or cut. A combination that leaves nothing is refused.

**Rationale.** Tools such as a gear generator make bodies that then belong to a larger part (SRC-27#p17).

**Verification.** Volumes and body counts.
