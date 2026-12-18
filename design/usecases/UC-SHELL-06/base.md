---
id: UC-SHELL-06
title: Learn the toolbar from its pictures
status: active
version: 0.1.0
rev: 0
maturity: draft
area: SHELL
serves: [F-TYPE-5]
realizes: [F-TYPE-5.UC-1, F-TYPE-5.UC-2]
satisfies: [F-TYPE-5.AC1, F-TYPE-5.AC2, F-TYPE-5.AC3, F-TYPE-5.AC4]
persona: [all]
screens: [SCR-SHELL-05]
flow: FL-SHELL-06
source: [SRC-16#p33, SRC-28#p21, SRC-28#p22]
hash: 92d2bf709edf
pins: [definition@0.4.3, design@0.8.0]
---

G1: Choose the right tool from its picture, and later take the space back.
P1: Guided mode is on and pictures are showing.
T1: The member knows the shape they want but not the tool's name.
S1: The member reads the cards in SCR-SHELL-05 and clicks the one whose "after" picture matches.
S2: After each tool on the bar has been used 20 times, the strip offers to hide the pictures.
S3: The member clicks "Hide pictures"; the toolbar becomes compact.
S4: Later the member pauses on a button for half a second and sees the same picture.
X1: S2 — the member clicks "Keep them" → the pictures stay and the offer is not made again
X2: S2 — the member clicks "Hide pictures" at the end of the toolbar before any offer → the toolbar is compact from then on
O1: The choice is stored for the member and used on every computer that shares their profile folder.
<!-- file: prose.md -->
The app never changes the toolbar by itself, so nobody wonders where the pictures went.
