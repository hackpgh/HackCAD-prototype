**Requirement.** Before auto layout is built, a short experiment finds out whether automatic placement is good enough on the tutorial boards. It runs without a user interface on two stored boards: the night light (70 × 50 mm, single-sided, 10 connections) and the handheld controller (220 × 88 mm, 22 connections, with its buttons and stick fixed).

At least two methods are compared, each with ten starting seeds: keeping the breadboard arrangement as it is, and improving it from there. Every run records the length and crossings of the airwires, how many connections Route assist then completes without a jumper, how many jumpers the rest need, overlaps, moved fixed parts, and the time. The numbers go to a CSV file that can be reproduced.

A method is good enough when:

- on the night light at least 9 of 10 connections are routed without a jumper and at most 1 jumper is needed, in at least 8 of 10 seeds;
- on both boards no parts overlap, no fixed part has moved, and placement takes at most 2 s.

The result is written on the issue: each target met or not, the chosen method and its weights, pictures of the best and worst board, and the decision. If nothing meets the targets, auto layout starts with the plain breadboard arrangement and the router does the rest. The experiment stops after three working days, whatever it has by then, and its code is not shipped.

**Rationale.** Poor automatic placement is a named risk: members would give up on promotion or mill boards with needless jumpers (SRC-15#p62). The night light target comes from the tutorial, which shows 9 of 10 routed and one jumper. The number of seeds, the 8 of 10 share, the 2 s and the three days are assumed.

**Verification.** The measuring code is tested on a tiny board with known answers. The developer reviews the note before the auto layout work starts.
