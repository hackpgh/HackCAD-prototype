---
id: F-MOT-4
title: Spring and lift hardware check
status: active
version: 0.2.0
rev: 0
page: FEAT.MOT
slot: features
order: 4
source: [SRC-15#p27, SRC-16#p32, SRC-18#p37, SRC-26#p13, SRC-26#p14]
requires: [F-MOT-1]
hash: b583c48ef520
---

G1: A member finds out that a lift or spring does not suit the part it carries before buying it.
C1: A mechanism with a spring range shows the moving part's weight against it, live, as green, amber or red (UF-47, Must).
C2: When the weight is outside the range, a model that suits it is suggested (UF-47, Must).
C3: The effect on the part is stated in plain words (SRC-26#p13, step 12, Must).
AC1: A 10.2 lb panel on a mechanism rated 14 to 22 lb shows amber, says that it would rise a little on its own, and suggests the light-duty mechanism (SRC-26#p13, step 12) (UC-1).
AC2: Making the panel heavier until it weighs 14 lb turns the result green without reopening anything (UC-1).
AC3: A panel heavier than the range shows red and says that it may fall (UC-1).
AC4: A part with no material says that its weight is unknown and shows no colour (UC-1).
