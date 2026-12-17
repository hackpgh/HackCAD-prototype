---
id: R-HIST-006
title: Repair a lost or likely reference
status: active
version: 0.10.15
rev: 2
page: REQ.HIST
slot: reqs
order: 6
requires: [R-HIST-003, R-HIST-005]
source: [F-HIST-2.AC3, F-HIST-2.AC4, F-HIST-2.AC5, F-HIST-2.AC7, F-HIST-2.AC8]
constrained_by: [A-NAME-1, A-EVAL-1, A-DOC-1, A-FILE-1, A-UI-1, M-FEAT-1, M-SKT-1]
design: [DLG-MODEL-01.E7, DLG-MODEL-01.E8, DLG-MODEL-01.E9, DLG-MODEL-01.I2, DLG-MODEL-01.S2, DLG-MODEL-01.S3, DLG-MODEL-01.S4, DLG-MODEL-01.S5]
hash: ba670be2cb4e
pins: [specification@0.10.28]
refs: [A-DOC-1, A-EVAL-1, A-FILE-1, A-NAME-1, A-UI-1, R-HIST-005]
---

C1: A-EVAL-1 MUST set a step with at least one lost reference to failed, and MUST NOT build it with its remaining references.
C2: A-EVAL-1 MUST keep a sketch whose face is lost or likely on its last known plane, with all its geometry, in state check, and build the steps that use it.
C3: A-NAME-1 MUST describe each lost or likely reference in words: its kind, its neighbours and the step that made it.
C4: A-DOC-1 MUST offer a command that replaces a reference by a picked element, one that confirms a likely match, and one that removes the reference from a step that takes several.
C5: A-DOC-1 MUST refuse an element of the wrong kind, and one that does not exist in the part just before the step.
C6: A-DOC-1 MUST store the name and the fingerprint of the new element, rebuild from the repaired step, and make the whole repair one undo step.
C7: A-DOC-1 MUST allow a step to be deleted although later steps use it, after naming those steps; their references then follow R-HIST-005.
C8: A-FILE-1 MUST save references that are likely or lost with their stored name and fingerprint, so that they have the same state after reopening.
C9: A-UI-1 MUST show the part as it is just before the step while the member picks, accept only the kind needed, and outline the first candidate in amber.
C10: A-UI-1 MUST show "Nothing similar was found · click an edge in the model" (or "a flat face", "a corner") when there is no candidate.
C11: When a file is opened and a sketch does not find its face, A-DOC-1 MUST keep it where the fingerprint says that the face was, in state check, and MUST NOT count this as a change of the file.
C12: A-DOC-1 MUST offer, for a projected shape that has lost its edge, a command that ends the following and keeps the shape as it is, and the whole of it MUST be one undo step.
C13: A-UI-1 MUST show, for a likely or lost reference, the old place and every candidate with how alike it is in per cent, change nothing until the member accepts one, picks another part or keeps the shape, and make each of these one undo step; two candidates about equally alike are shown as lost, with both as candidates.
V1: A fillet that lost its edge is repaired by each of the three commands and by undo.
