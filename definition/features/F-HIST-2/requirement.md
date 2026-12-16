---
id: F-HIST-2
title: Edits keep downstream references; failed rebuild recovery
status: active
version: 0.4.4
rev: 1
page: FEAT.HIST
slot: features
order: 2
requires: [F-HIST-1]
source: [SRC-15#p3, SRC-15#p9, SRC-15#p17, SRC-15#p45, SRC-15#p57, SRC-15#p58, SRC-15#p60, SRC-15#p61, SRC-16#p6, SRC-16#p11, SRC-16#p13, SRC-16#p14, SRC-25#p5, SRC-25#p8, SRC-28#p5, SRC-29#p7, SRC-29#p9]
hash: 3807c6181c20
refs: [UC-1, UC-10, UC-2, UC-3]
---

G1: A change early in a design does not silently break, or silently move, the steps that come after it; when a step really cannot be rebuilt, the member can see why and repair it.
C1: A step that uses a face, edge or corner keeps using the same one after any earlier step changes (Must, PM-3).
C2: When HackCAD has to choose the most likely match, it says so on the step and lets the member confirm it or pick another; it never guesses silently.
C3: When nothing matches well enough, the step asks for a new pick and shows the closest match; it never builds on something unrelated.
C4: A step that fails keeps its settings, the rest of the project stays usable, and the last good model stays on screen.
C5: A failed step explains the cause in plain words and offers fixes the member can apply directly (UC-10 in the design document).
C6: The member can always carry on by suppressing the failed step or undoing the edit.
AC1: After the cell outline, the bin size or the wall of the storage bin is changed, its edge profile, shell, stacking lip and dividers still sit on the same faces and edges, with nothing picked again (UC-1) (SRC-25#p5, step 4; SRC-25#p8, step 7).
AC2: At least 95% of the test edits in the corpus of tutorial models rebuild without an error, and in none of them does a step end up on a wrong face or edge without being marked (UC-1) (SRC-15#p3).
AC3: A step that was matched by likeness is marked until the member confirms it or picks another, also after saving and reopening (UC-2).
AC4: When the edge a fillet used no longer exists, the fillet shows as failed and names the missing edge, the steps after it are marked as not built, and the last good model stays visible (UC-2) (SRC-16#p14).
AC5: Picking a replacement rebuilds the failed step and everything after it in one action that can be undone (UC-2).
AC6: A fillet that is too large for its edge says so in one sentence and offers a size that works, a way to edit it and a way to suppress it (UC-3) (SRC-16#p11).
AC7: No failure of a step closes the application, loses a setting of any step, or stops the member from editing, saving or undoing (UC-3) (SRC-15#p57).
AC8: A part that looks about as much like the old one as another does is not chosen: the step shows the old place and the candidates with how alike each is, and changes nothing until the member accepts one, picks another or keeps the shape; each of these is one undo step (UC-2).
N1: This is the highest technical risk of the project (SRC-15#p60). The corpus is built from the tutorial models from the first modelling stage onward, and its failures are fixed before features are added (SRC-29#p9).
