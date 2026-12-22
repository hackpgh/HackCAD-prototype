---
id: UC-SHELL-08
title: Set HackCAD up for the way I work
status: active
version: 0.1.0
rev: 0
maturity: draft
area: SHELL
serves: [F-APP-5, F-TYPE-4]
realizes: [F-APP-5.UC-2, F-TYPE-4.UC-2]
satisfies: [F-APP-5.AC4, F-APP-5.AC5, F-TYPE-4.AC3]
persona: [all]
screens: [DLG-SHELL-03, SCR-SHELL-02]
flow: FL-SHELL-08
source: [SRC-16#p10, SRC-16#p11, SRC-16#p34, SRC-16#p35]
hash: 343d7b6a21cb
pins: [definition@0.11.2, design@0.16.15]
---

G1: Make the app readable and usable for this member only.
P1: HackCAD is open, perhaps on a shared computer.
T1: Text is too small, the guidance is not wanted, or a mouse is not used.
S1: The member presses Ctrl/Cmd+K, types "scale" and presses Enter; DLG-SHELL-03 opens at "Interface scale".
S2: The member chooses 200 %, then "High contrast"; the app changes at once.
S3: The member turns guided mode off, here or with G.
S4: In SCR-SHELL-02 the member moves between regions and runs tools from the keyboard.
X1: S3 — the profile folder cannot be reached → the change is kept on this computer until it can be
O1: The settings are stored in the member's profile folder; other members' settings are unchanged.
