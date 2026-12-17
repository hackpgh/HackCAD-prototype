---
id: R-HIST-005
title: Find each reference again after a rebuild, or say that it is a guess
status: active
version: 0.10.14
rev: 1
page: REQ.HIST
slot: reqs
order: 5
requires: [R-HIST-004]
source: [F-HIST-2.AC1, F-HIST-2.AC2, F-HIST-2.AC3]
constrained_by: [A-NAME-1, A-EVAL-1, A-FILE-1, M-FEAT-1]
hash: 264a23e551cf
pins: [specification@0.10.15]
refs: [A-EVAL-1, A-NAME-1]
---

C1: A-NAME-1 MUST store each reference as its kind (face, edge or corner), its name, the part it belongs to, and a fingerprint: geometry type, centre, direction, size, neighbour names, the diagonal of the body's bounding box, and how many elements had the name.
C2: A-NAME-1 MUST give every reference one result before its step is evaluated: found, likely or lost.
C3: A-NAME-1 MUST return found when the name belongs to exactly one element and is not weak, unless several had it when the fingerprint was made and this one has other neighbours than the one that was chosen.
C4: When the name belongs to several pieces, A-NAME-1 MUST return found with all pieces for an input that takes several elements, and found for an input that needs only a plane when all pieces lie in one plane; when the reference meant one piece and exactly one has the neighbours of the fingerprint, it MUST return that one.
C5: In every other case A-NAME-1 MUST compare the fingerprint with all elements of the same kind and geometry type in the same body, as scored in C6.
C6: A-NAME-1 MUST compute the score as 0.40 × neighbours + 0.25 × direction + 0.25 × position + 0.10 × size, each from 0 to 1 as defined in the prose table.
C7: A-NAME-1 MUST return likely when the best score is at least 0.80 and at least 0.10 above the second best, and lost otherwise.
C8: A-NAME-1 MUST return lost, without comparing, when the step that made the element is suppressed or not built, and name that step.
C9: A-EVAL-1 MUST set a step that was built with a likely reference to check.
C10: A-NAME-1 MUST keep the stored name and fingerprint unchanged while a reference is likely or lost, and MUST return to found by itself when the stored name exists again.
C11: A-NAME-1 MUST renew the fingerprint only when a complete rebuild ended with the reference found.
C12: A-NAME-1 MUST return, for a lost reference, up to three candidates with a score of at least 0.40, best first.
C13: A-NAME-1 MUST NOT return an element by its position in a kernel list in any case.
C14: A-NAME-1 MUST return lost, without candidates, when the name is not found and no fingerprint is stored.
C15: A step that keeps its own last state, as a sketch its plane or a projected shape its form, MUST NOT move to a likely match before a person accepts it.
V1: Each result is provoked in a small part, with the score computed by hand.
