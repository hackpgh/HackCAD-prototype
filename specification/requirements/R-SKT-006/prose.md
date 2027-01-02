**Requirement.** Whenever the model rebuilds, the sketch's plane is worked out again from its face, and the drawing moves with it. Inside the sketch nothing changes: every shape keeps its place relative to the sketch's origin. The face is taken as it was when the sketch was drawn: a later feature that joins material to that face or cuts into it does not move the sketch, nor what was built from it. It makes no difference which earlier step moves the face: the one the face belongs to, the sketch that one was made from, a cut between them, or a step of another part.

If the face no longer exists, the sketch is kept exactly as it was, in its last position, and marked as having lost its face. A feature after the sketch that fails does not count: the face is still there before it, so the sketch stays on it and is not marked. A banner says so and offers Pick a new face. Choosing one attaches the same drawing there, and one undo takes it back.
If the same face comes back, by an undo or because a formula gives the body a size again, the sketch lies on it again without being asked. It is never put on another face in its place: only the member chooses a new one.

**Rationale.** SRC-15 says that a sketch whose face disappears is "flagged, not deleted". Losing a drawing because of an earlier edit is exactly what makes members distrust a history.

**Verification.** The face is moved, resized and removed in turn; the sketch moves, moves, and is kept and flagged.

- TC-1 (GoogleTest): The plane follows.
- TC-2 (GoogleTest): The face disappears.
- TC-3 (Qt Test): Attach again.
- TC-4 (GoogleTest): The face returns.
- TC-5 (GoogleTest): Another face is never taken.
- TC-6 (GoogleTest): A later feature on the face.
- TC-7 (GoogleTest): A later feature fails.
- TC-8 (GoogleTest): An earlier step moves the face.
