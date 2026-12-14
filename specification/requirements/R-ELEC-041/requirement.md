---
id: R-ELEC-041
title: Automatic single-sided routing with jumpers
status: active
version: 0.3.0
rev: 1
page: REQ.ELEC
slot: reqs
order: 41
source: [F-ELEC-4.C4, F-ELEC-4.AC3, F-ELEC-4.AC11, SRC-15#p32, SRC-15#p45, SRC-21#p10, SRC-21#p14, SRC-28#p13]
requires: [R-ELEC-018, R-ELEC-040]
constrained_by: [A-ELEC-2]
design: [SCR-ELEC-05.E3]
hash: 80a9279dbd52
refs: [A-ELEC-2, R-ELEC-018]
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
