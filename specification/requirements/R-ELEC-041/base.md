---
id: R-ELEC-041
title: Automatic single-sided routing with jumpers
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 41
source: [F-ELEC-4.C4, F-ELEC-4.AC3, F-ELEC-4.AC11, SRC-15#p32, SRC-15#p45, SRC-21#p10, SRC-21#p14, SRC-28#p13]
requires: [R-ELEC-018, R-ELEC-040]
constrained_by: [A-ELEC-2]
design: [SCR-ELEC-05.E3]
hash: 66e91765a949
---

C1: A-ELEC-2 MUST route all open connections of a single-sided board with a grid maze router at the board's rules, on the copper side only.
C2: A-ELEC-2 MUST route supply and ground nets first and then the other nets from the shortest to the longest airwire, and take up and route again a net that blocks another, at most 10 rounds.
C3: A-ELEC-2 MUST keep locked traces and jumpers in place.
C4: A-ELEC-2 MUST return a board without design errors, in which a connection that could not be routed stays an airwire.
C5: A-ELEC-2 MUST name for each connection left open the nets or locked parts that it would have to cross on its cheapest path.
C6: A-ELEC-2 MUST work out for each open connection a jumper that meets R-ELEC-018, and return it as a proposal without adding it to the board.
C7: A-ELEC-2 MUST prefer fewer open connections when the priority is Fewest jumpers, and a smaller outline first when it is Smallest board.
C8: A-ELEC-2 MUST route a board of 30 parts and 60 connections within 5 s and stop within 100 ms when cancelled.
C9: A-ELEC-2 MUST place and route the connections of a double-sided board by running Route assist net by net in the same order.
V1: The night light on 70 × 50 mm ends with at least 9 of 10 connections and no design errors, and an open one comes with its blocking net and a jumper.
<!-- file: TC-1.md -->
---
id: TC-1
title: Night light (S9 step 8)
verifies: [C1, C2, C4]
---

GoogleTest.
Given the promoted night light on 70 × 50 mm with seed 1, when it is placed and routed, then at least 9 of 10 connections are copper, all copper is on one side, the design check gives 0 errors, and a run without rounds routes no more than this.
<!-- file: TC-2.md -->
---
id: TC-2
title: A crossing that cannot be avoided
verifies: [C5, C6]
---

GoogleTest.
Given a single-sided board with locked parts whose pads A, B, A, B lie in this order along the outline closer than one trace to the edge, when it is routed, then exactly 1 of 2 connections is made, the open one names the other net, and a jumper is proposed that, when added, gives 2 of 2 and 0 errors; before that the board has no jumper.
<!-- file: TC-3.md -->
---
id: TC-3
title: Locked traces, priority, two sides, speed
verifies: [C3, C7, C8, C9]
---

GoogleTest.
Given a locked trace, then it is identical after routing.
Given the night light with Fit to parts, when it is laid out once per priority, then Smallest board gives an outline no larger than Fewest jumpers, and Fewest jumpers leaves no more connections open.
Given the crossing of TC-2 on two layers, then both connections are made with vias.
Given a generated board with 30 parts and 60 connections, then routing takes under 5 s (release build) and a cancel returns within 100 ms.
<!-- file: TC-M1.md -->
---
id: TC-M1
title: Auto-laid night light, milled and working (stage gate)
verifies: [C1, C4]
---

Manual, on the space's Genmitsu, with a member who knows the machine.
Given the night light promoted and laid out automatically, with the proposed jumper accepted if a connection was open, when it is milled, soldered in the order of its build sheet and plugged in, then a multimeter finds no connection between different nets, the LED turns on when the sensor is covered, and the button toggles it.
<!-- file: prose.md -->
**Requirement.** After placement, HackCAD routes the copper side on a fine grid at the bit's rules. Supply and ground come first, then the other nets from short to long. A net that blocks another is taken up and tried again, for at most 10 rounds. Locked traces stay.

The result never breaks the rules. A connection that does not fit stays open, and the result says what is in its way: "5V has to cross D2." For each open connection a jumper is worked out and offered; the board gets it only when the member accepts. On the night light at least 9 of 10 connections are routed this way.

With the priority Fewest jumpers the router looks for the fewest open connections. With Smallest board a smaller outline comes first. A board with 30 parts and 60 connections takes at most 5 s. Double-sided boards are routed net by net with Route assist.

**Rationale.** Small boards with through-hole parts suit a simple grid router in HackCAD's own core (SRC-15#p45). SRC-28#p13 adds jumpers without asking; the tutorial, which is newer and is the acceptance scenario, shows the open connection and lets the member decide (SRC-21#p10–p12), so that is what is built. Freerouting for double-sided boards is not planned in version 1. Rounds and times are assumed.

**Verification.** Core tests route the night light, a board that cannot be routed on one side, and a large generated board. The stage gate is a night light that was laid out automatically, milled on the space's CNC, and works when it is plugged in.
