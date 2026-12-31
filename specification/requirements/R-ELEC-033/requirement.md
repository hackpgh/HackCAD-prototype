---
id: R-ELEC-033
title: Paste a pin list and export an Arduino header
status: active
version: pending
rev: 1
page: REQ.ELEC
slot: reqs
order: 33
source: [F-ELEC-6.C3, F-ELEC-6.C4, F-ELEC-6.AC5, F-ELEC-6.AC6, SRC-15#p29, SRC-24#p21]
requires: [R-ELEC-032]
constrained_by: [A-ELEC-1, A-XCH-1, A-UI-1]
design: [SCR-ELEC-06.E3, SCR-ELEC-06.S3, SCR-ELEC-07.E5, SCR-ELEC-07.E6, SCR-ELEC-07.S5]
hash: 35ce75f2c88f
pins: [specification@0.21.4]
refs: [A-ELEC-1, A-UI-1, A-XCH-1]
---

C1: A-ELEC-1 MUST read a pasted list with one connection per line, two pins written as part and pin ("U1 D9", "U1.D9") separated by a tab, comma, "->", "→" or " to ", with an optional net name after a colon, and skip empty lines and lines that start with #; a text over 64 KB or 1000 lines, or a line over 500 letters, is refused.
C2: A-ELEC-1 MUST match part and pin names without regard to capital letters, against designators first and then part names that occur once.
C3: A-ELEC-1 MUST return for each line either the connection it makes or the reason it cannot be used, with the closest known name when one differs by at most two letters.
C4: A-UI-1 MUST show this result before anything is added, and add the good lines as one undo step when the member confirms.
C5: A-XCH-1 MUST export the pin map as a C header with one line `#define NAME number` per pin in use, sorted by name, include guards, and a comment with the project name.
C6: A-ELEC-1 MUST make each name from the part and its signal in capital letters, digits and underscores, starting with a letter, that is no word with a meaning in an Arduino program, and let the member change it; what is typed is turned into such a name.
C7: A-XCH-1 MUST refuse the header while two names are equal, naming both pins.
V1: The toaster's header has LED_PIN 8, MOTOR_IN1 4 and MOTOR_IN2 5.
