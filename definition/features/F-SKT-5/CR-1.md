---
id: F-SKT-5.CR-1
target: F-SKT-5
kind: clarification
version: 0.4.4
date: 2026-12-16
issue: "#178"
summary: "built since #168 (#18 #19 #22 #24 #27 #28 #177): measurable bars for the conflict card, naming, background rebuild and dimension values; F-SKT-6 requires F-HIST-2 (#178)"
from: 4a9bdce484e8
to: b80995592c96
---

## Clauses

@ C5 insert after C4
+ Must: show the card within 3 seconds for any clash, however large the sketch, and keep the window usable while it is worked out.
@ AC5 insert after AC4
+ For each of the clashes of the test sketches, the card shows within 3 seconds; over the 440 random wishes on 11 sketches the mean is under 0.2 seconds (UC-1).
@ AC6 insert after AC5
+ Every way out offered on the card, when chosen, leaves a sketch that solves with no rule left unmet, and each clash offers at least one way (UC-1).
@ AC7 insert after AC6
+ When a way out needs more than one rule removed, the card names every rule it removes (UC-1).

## Files

(none)
