---
id: F-ELEC-7
title: Electronics part checks, cables and helpers
status: active
version: 0.2.0
rev: 0
page: FEAT.ELEC
slot: features
order: 7
source: [SRC-15#p22, SRC-15#p23, SRC-15#p28, SRC-18#p38, SRC-19#p8, SRC-19#p16, SRC-19#p21, SRC-22#p18, SRC-23#p12, SRC-23#p13, SRC-24#p20, SRC-27#p20]
requires: [F-ELEC-6, F-ELEC-9, F-LIB-1, F-ASM-1, F-ASM-2]
hash: 19807b46411f
pins: [definition@0.11.2]
---

G1: A member who does not know the dangers and quirks of electronic parts wants to be warned before building something unsafe or a screen that does not line up.
C1: Must: an emergency stop that does not break motor power, directly or through a relay, is flagged (UF-01).
C2: Should: a battery pocket asks the member to confirm the basics of battery safety (UF-61).
C3: Should: cables are parts with a smallest bend, and their path is checked in the assembly (UF-58).
C4: A cable chain is sized from the travel and the cable's smallest bend.
C5: Must: a display knows where its picture is, and an unlisted display can be measured (UF-57).
C6: Should: a board that is not in the library can be traced from a photo taken over a ruler (UF-07).
AC1: The mill's emergency stop passes the check when it breaks the mill's power through the relay, and is flagged as an error when it is wired only to a controller pin (UC-1) (SRC-23#p12, step 11).
AC2: A battery pocket lists three points to confirm (protected cell, fuse, no sharp edges nearby) and stays marked as unconfirmed until all three are confirmed (UC-1) (SRC-19#p21, step 18).
AC3: A cable bent tighter than its smallest bend is pointed out with its name and both values (UC-2).
AC4: The slider's pan motor cable gets a chain long enough for the full travel, with a bend no tighter than the cable allows (UC-2) (SRC-27#p20, step 19).
AC5: A screen window made for a 5 in display is centred on the picture area and not on the module (UC-3) (SRC-19#p16, step 13).
AC6: A display that is not in the library can be used after its module and picture area have been measured with callipers (UC-3) (SRC-19#p16, step 13).
AC7: A board traced from a photo has the size the member typed, and its holes and ports are in proportion (UC-3) (SRC-23#p13, step 12).
