---
id: F-SKT-5
title: Conflict card
status: active
version: pending
rev: 1
page: FEAT.SKT
slot: features
order: 5
source: [SRC-15#p15, SRC-15#p40, SRC-18#p7, SRC-18#p11]
requires: [F-SKT-3, F-SKT-4]
hash: b80995592c96
refs: [UC-1]
---

G1: A member is never stopped by an edit the sketch refuses without saying why.
C1: Must: explain a clash between rules in words, naming the rules and their values (SK-8).
C2: Must: offer three ways out: keep the new one, keep the old one, or make the new one a reference (SK-8).
C3: Must: change nothing in the sketch until the member has chosen (SK-8).
C4: Must: drop a rule that is already implied, with a brief note (SK-8).
C5: Must: show the card within 3 seconds for any clash, however large the sketch, and keep the window usable while it is worked out.
AC1: Setting a width of 50 on a shape whose halves are each 30 shows "Width is 50, but the two halves are 30 + 30 = 60", and the geometry has not moved (UC-1).
AC2: Keep new leaves the width at 50 and removes the clashing rule; keep old leaves the halves at 30; make reference shows the width as (60) and enforces nothing (UC-1).
AC3: Adding a second horizontal rule to a line that is already horizontal adds nothing and shows a brief note (UC-1).
AC4: One undo returns the sketch to its state before the choice (UC-1).
AC5: For each of the clashes of the test sketches, the card shows within 3 seconds; over the 440 random wishes on 11 sketches the mean is under 0.2 seconds (UC-1).
AC6: Every way out offered on the card, when chosen, leaves a sketch that solves with no rule left unmet, and each clash offers at least one way (UC-1).
AC7: When a way out needs more than one rule removed, the card names every rule it removes (UC-1).
