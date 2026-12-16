---
id: R-HIST-005
title: Find each reference again after a rebuild, or say that it is a guess
status: active
version: 0.2.0
rev: 0
page: REQ.HIST
slot: reqs
order: 5
requires: [R-HIST-004]
source: [F-HIST-2.AC1, F-HIST-2.AC2, F-HIST-2.AC3]
constrained_by: [A-NAME-1, A-EVAL-1, A-FILE-1, M-FEAT-1]
hash: 51f3a2a43434
pins: [specification@0.5.0]
---

C1: A-NAME-1 MUST store each reference as its kind (face, edge or corner), its name, the part it belongs to, and a fingerprint: geometry type, centre, direction, size, neighbour names and the diagonal of the body's bounding box.
C2: A-NAME-1 MUST give every reference one result before its step is evaluated: found, likely or lost.
C3: A-NAME-1 MUST return found when the name belongs to exactly one element and is not weak.
C4: When the name belongs to several pieces, A-NAME-1 MUST return found with all pieces for an input that takes several elements, and found for an input that needs only a plane when all pieces lie in one plane.
C5: In every other case A-NAME-1 MUST compare the fingerprint with all elements of the same kind and geometry type in the same body, as scored in C6.
C6: A-NAME-1 MUST compute the score as 0.40 × neighbours + 0.25 × direction + 0.25 × position + 0.10 × size, each from 0 to 1 as defined in the prose table.
C7: A-NAME-1 MUST return likely when the best score is at least 0.80 and at least 0.10 above the second best, and lost otherwise.
C8: A-NAME-1 MUST return lost, without comparing, when the step that made the element is suppressed or not built, and name that step.
C9: A-EVAL-1 MUST set a step that was built with a likely reference to check.
C10: A-NAME-1 MUST keep the stored name and fingerprint unchanged while a reference is likely or lost, and MUST return to found by itself when the stored name exists again.
C11: A-NAME-1 MUST renew the fingerprint only when a complete rebuild ended with the reference found.
C12: A-NAME-1 MUST return, for a lost reference, up to three candidates with a score of at least 0.40, best first.
C13: A-NAME-1 MUST NOT return an element by its position in a kernel list in any case.
V1: Each result is provoked in a small part, with the score computed by hand.
<!-- file: TC-1.md -->
---
id: TC-1
title: Found after a size change
verifies: [C1, C2, C3, C11, C13]
---

GoogleTest.

**Given** an 80 × 40 × 10 mm plate (line-1 to line-4; line-3 is the 80 mm back edge) with fillet-2 on the top back edge {`…/end`, `extrude-1/line-3/side`}; the kernel adapter shuffles its lists on each call.

**When** the width becomes 120 mm and the thickness 25 mm.

**Then** the reference is found, the fillet lies on the top back edge, and the stored fingerprint now holds length 120 mm and the new diagonal.
<!-- file: TC-2.md -->
---
id: TC-2
title: Divided edge and divided face
verifies: [C4]
---

GoogleTest.

**Given** the plate with a fillet on the top back edge and a sketch on its top face.

**When** an earlier step cuts a 10 mm slot across the top from front to back.

**Then** both references are found: the fillet rounds both pieces of the edge, and the sketch stays on the top plane.
<!-- file: TC-3.md -->
---
id: TC-3
title: A line drawn again gives a likely match
verifies: [C5, C6, C7, C9, C10]
---

GoogleTest.

**Given** the plate of TC-1 at 80 × 40 × 10 mm.

**When** line-3 is deleted and line-9 is drawn in the same place; afterwards the deletion is undone.

**Then** the best candidate scores 0.84 (neighbours 3 of 5 names = 0.6; direction, position and size 1), the next best at most 0.63; the result is likely, the fillet is built on the same edge, the step is in state check, and the stored name still contains line-3. After the undo the result is found and the state built.
<!-- file: TC-4.md -->
---
id: TC-4
title: Moved too far, or two equal candidates
verifies: [C7, C12]
---

GoogleTest.

**Given** (a) the plate, with line-3 drawn again 15 mm further back; (b) a 100 × 20 × 5 mm plate with Ø6 holes at X 30, 50 and 70 and a chamfer on the middle one.

**When** (b) the middle circle is deleted; both parts are evaluated.

**Then** (a) the best score is 0.67 and the result is lost, with that edge as first candidate; (b) the edges of both other holes score the same 0.54, the result is lost, and both are returned as candidates.
<!-- file: TC-5.md -->
---
id: TC-5
title: The maker is suppressed
verifies: [C8]
---

GoogleTest.

**Given** the plate with a joined block (extrude-3) and a fillet on an edge of the block.

**When** extrude-3 is suppressed.

**Then** the result is lost with the reason "extrude-3 is suppressed", and no candidate was scored.
<!-- file: prose.md -->
**Requirement.** Before a step is built, each of its references gets one of three results.

**Found.** Exactly one element has the stored name. If a cut has divided the element, a step that takes several edges or faces, such as a fillet, uses all the pieces, and a sketch that only needs a plane uses the common plane of the pieces. The member sees nothing.

**Likely.** The name no longer exists, or it is weak or ambiguous. HackCAD then compares a stored description of the element (its fingerprint) with every element of the same kind and shape type in the same body. The score has four parts:

| Part | Weight | Value from 0 to 1 |
|---|---|---|
| Neighbours | 0.40 | names shared by both neighbour lists ÷ names in either list; for an edge the list is its two faces and the faces at its ends |
| Direction | 0.25 | cosine of the angle between normals, axes or tangents, at least 0; 1 for shapes without a direction |
| Position | 0.25 | 1 − distance between centres ÷ (0.25 × stored diagonal of the body), at least 0 |
| Size | 0.10 | smaller ÷ larger area or length; 1 for corners |

The best element is used if it scores at least 0.80 and is at least 0.10 ahead of the next. The step is then built and marked "check".

**Lost.** Nothing scores high enough, or two elements are too similar to choose between. The step is not built (R-HIST-006). Up to three candidates with a score of at least 0.40 are kept for the repair card. If the step that made the element is suppressed or not built itself, the result is lost at once and that step is named, because switching it on is the right repair.

A guess is never written into the stored reference. It is made again on every rebuild from the last certain description, so guesses cannot build on guesses and drift away. If the original element returns, for example after an undo, the reference is found again and the mark disappears. The weights and limits are assumed; they are constants in one place and are tuned against the corpus (R-HIST-007).

**Rationale.** Names alone fail when a member deletes a line and draws it again: the new line has a new ID although the part looks the same. Likeness handles that case, but a wrong silent guess is worse than a failure, because it shows up only in the finished part. Hence the high limit, the lead over the second best, and the mark (SRC-15#p45, SRC-15#p61).

**Verification.** Small parts are built so that each result occurs, with scores worked out by hand.
