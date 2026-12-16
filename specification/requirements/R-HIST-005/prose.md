**Requirement.** Before a step is built, each of its references gets one of three results.

**Found.** Exactly one element has the stored name. If a cut has divided the element, a step that takes several edges or faces, such as a fillet, uses all the pieces, and a sketch that only needs a plane uses the common plane of the pieces. The member sees nothing. When someone chose one of several pieces, the piece with the same neighbours is taken. If only another piece is left, it has the right name and is still the wrong one, so it is compared like a new one.

**Likely.** The name no longer exists, or it is weak or ambiguous. HackCAD then compares a stored description of the element (its fingerprint) with every element of the same kind and shape type in the same body. The score has four parts:

| Part | Weight | Value from 0 to 1 |
|---|---|---|
| Neighbours | 0.40 | names shared by both neighbour lists ÷ names in either list; for an edge the list is its two faces and the faces at its ends |
| Direction | 0.25 | cosine of the angle between normals, axes or tangents, at least 0; 1 for shapes without a direction |
| Position | 0.25 | 1 − distance between centres ÷ (0.25 × stored diagonal of the body), at least 0 |
| Size | 0.10 | smaller ÷ larger area or length; 1 for corners |

The best element is used if it scores at least 0.80 and is at least 0.10 ahead of the next. The step is then built and marked "check". A sketch does not move to the guess: it can stay where it was, so it does until a person accepts the match, and so does a shape that follows an edge.

**Lost.** Nothing scores high enough, or two elements are too similar to choose between. The step is not built (R-HIST-006). Up to three candidates with a score of at least 0.40 are kept for the repair card. If the step that made the element is suppressed or not built itself, the result is lost at once and that step is named, because switching it on is the right repair.

A guess is never written into the stored reference. It is made again on every rebuild from the last certain description, so guesses cannot build on guesses and drift away. If the original element returns, for example after an undo, the reference is found again and the mark disappears. Files from before fingerprints hold only names; the fingerprints are added while the names are found, and without one there is nothing to compare. The weights and limits are assumed; they are constants in one place and are tuned against the corpus (R-HIST-007).

**Rationale.** Names alone fail when a member deletes a line and draws it again: the new line has a new ID although the part looks the same. Likeness handles that case, but a wrong silent guess is worse than a failure, because it shows up only in the finished part. Hence the high limit, the lead over the second best, and the mark (SRC-15#p45, SRC-15#p61).

**Verification.** Small parts are built so that each result occurs, with scores worked out by hand.
