---
id: F-ELEC-4
title: Promote and auto layout
status: active
version: 0.2.0
rev: 0
page: FEAT.ELEC
slot: features
order: 4
source: [SRC-15#p7, SRC-15#p8, SRC-15#p32, SRC-15#p33, SRC-15#p45, SRC-15#p62, SRC-16#p31, SRC-21#p9, SRC-21#p10, SRC-21#p11, SRC-21#p14, SRC-28#p12, SRC-28#p13, SRC-28#p14, SRC-28#p19, SRC-29#p4, SRC-29#p10]
requires: [F-ELEC-2, F-ELEC-3, F-ASM-4, F-CAM-8]
hash: fed327b9a6bf
pins: [definition@0.11.2]
---

G1: A member whose breadboard works wants a board they can mill, without starting the circuit again or learning to lay out traces.
C1: Must: a tested breadboard is promoted to a milled board or a perfboard in the same project, and the breadboard is kept (UF-100).
C2: Must: the board size, copper sides, machine and bit, parts side and priority are chosen once, with defaults that suit the space (UF-100).
C3: Must: rails become named nets such as 5V, 3V3 and GND (UF-100).
C4: Must: auto layout places the parts, then routes a single copper side, and falls back to jumpers where traces must cross; it runs on promotion and on request (UF-102).
C5: Must: auto layout moves only free parts, and partly placed parts only in their free directions (UF-106).
C6: Must: the result says how many connections were made, which one is stuck and what is in its way (UF-102).
C7: Must: traces follow a part as it moves, and traces the member drew or locked stay put (UF-103).
C8: Must: traces of different nets that overlap are shown at once with three possible fixes, and the board cannot be posted for milling until they are clear (UF-103).
C9: Should: the number of connections made is counted the same way everywhere (UF-114).
C10: The quality of automatic placement is measured on the tutorial boards before auto layout is built on it.
AC1: Promoting the night light to a 70 × 50 mm single-sided board gives a milled board with the same 6 parts and 10 connections, arranged as they sat on the breadboard, and the breadboard is still there (UC-1) (SRC-21#p9, step 7).
AC2: The breadboard's rails become the nets 5V and GND on the board (UC-1).
AC3: Auto layout of the night light makes at least 9 of 10 connections, and names the open one (5V) and the trace it would have to cross (D2) (UC-2) (SRC-21#p10, step 8).
AC4: A part the member has placed or locked is in exactly the same position after auto layout, and a part aligned on a line has moved only along that line (UC-2).
AC5: Asking again gives a different arrangement, and asking for a smaller board gives a smaller outline or says that none was found (UC-2).
AC6: Moving S1 next to the sensor shows its ground trace overlapping the A0 trace at once; moving S1 back clears the overlap and restores the board (UC-3) (SRC-21#p11, step 9).
AC7: A locked trace never moves; if a moved part makes it break the rules, it is pointed out (UC-3).
AC8: While any overlap remains, the board cannot be posted for milling, and the reason is given (UC-3).
AC9: The project tree, the layout result and the status all give the same count, for example 9 of 10 (UC-2) (SRC-21#p10, step 8).
AC10: A measured comparison on the night light and handheld boards shows whether automatic placement reaches the targets set for it, and records the decision for the auto layout work (UC-4) (SRC-15#p62).
AC11: A night light that was laid out automatically and milled on the space's CNC works when it is plugged in (UC-2) (SRC-21#p14).
N1: SRC-28#p13 has the router add jumpers by itself; the later tutorial (SRC-21#p10) leaves the crossing open and lets the member decide. The tutorial is followed: jumpers are worked out and offered, and added only when the member accepts them.
