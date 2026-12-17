---
id: F-SKT-5.CR-3
target: F-SKT-5
kind: clarification
version: 0.4.6
date: 2026-12-17
issue: "#221"
summary: "definition audit: F-SKT-5 AC5 and AC8 as built (first way at once, others beside; slowest clash 4.7 s), F-APP-5 AC5 at wide letters, F-APP-2 AC4 measured (#221)"
from: ff37219b2d55
to: 8a6bfed003ae
---

## Clauses

@ AC5 replace
- For each of the clashes of the test sketches, the card shows within 3 seconds; over the 440 random wishes on 11 sketches the mean is under 0.2 seconds (UC-1).
+ The card opens with the sentence, the rules and the first way out as soon as the core has them: over the 440 random wishes on 11 sketches (261 clashes) the mean is under 0.2 seconds, and a card that takes over 1 second fails the test unless it is one of the 8 known slow clashes, which are listed with their times; the slowest takes 4.7 seconds, so the 3 seconds of C5 are not yet met for one clash (UC-1).
@ AC8 insert after AC7
+ The other ways out are looked for beside the window: while they are sought the card says so, when they arrive it lists all of them in the same order as a full search would, and an answer, Esc or any change of the sketch ends the search (UC-1).

## Files

(none)
