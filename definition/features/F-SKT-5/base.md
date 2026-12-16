---
id: F-SKT-5
title: Conflict card
status: active
version: 0.2.0
rev: 0
page: FEAT.SKT
slot: features
order: 5
source: [SRC-15#p15, SRC-15#p40, SRC-18#p7, SRC-18#p11]
requires: [F-SKT-3, F-SKT-4]
hash: 4a9bdce484e8
---

G1: A member is never stopped by an edit the sketch refuses without saying why.
C1: Must: explain a clash between rules in words, naming the rules and their values (SK-8).
C2: Must: offer three ways out: keep the new one, keep the old one, or make the new one a reference (SK-8).
C3: Must: change nothing in the sketch until the member has chosen (SK-8).
C4: Must: drop a rule that is already implied, with a brief note (SK-8).
AC1: Setting a width of 50 on a shape whose halves are each 30 shows "Width is 50, but the two halves are 30 + 30 = 60", and the geometry has not moved (UC-1).
AC2: Keep new leaves the width at 50 and removes the clashing rule; keep old leaves the halves at 30; make reference shows the width as (60) and enforces nothing (UC-1).
AC3: Adding a second horizontal rule to a line that is already horizontal adds nothing and shows a brief note (UC-1).
AC4: One undo returns the sketch to its state before the choice (UC-1).
<!-- file: prose.md -->
**Problem.** Other programs refuse a rule with an error about over-constraining, or turn the whole sketch red. The member cannot tell which rules disagree.

**Change.** When a new rule or size disagrees with the ones already there, HackCAD marks the items involved and says what disagrees, in words: "Width is 50, but the two halves are 30 + 30 = 60". It offers to keep the new value and remove the clashing rule, to keep the old value, or to show the new one as a reference in grey brackets that nothing depends on. Nothing changes until one is picked.

A rule that only repeats what is already true is dropped with a brief note.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Settle two rules that disagree
---

**Actor.** A member adding a rule or a size.

**Precondition.** The new rule cannot hold together with the rules already in the sketch.

**Goal.** Understand the clash and decide which rule wins.

**Outcome.** The sketch holds the rules the member chose, and it is consistent again.
