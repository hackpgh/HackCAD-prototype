---
id: F-ASM-1
title: Instances and sub-assemblies
status: active
version: 0.2.0
rev: 0
page: FEAT.ASM
slot: features
order: 1
source: [SRC-15#p17, SRC-15#p20, SRC-15#p21, SRC-15#p45, SRC-15#p47, SRC-22#p16]
requires: [F-LIB-2]
hash: f485efa6858e
---

G1: A member can put many parts together, use the same part many times, and still work quickly.
C1: Parts, library components, boards and linked files are placed in an assembly as instances of one source (AS-1, Must).
C2: Instances can be grouped into named sub-assemblies that move as one and can be used more than once (MX-5, Must).
C3: Assemblies of 500 or more parts stay interactive (MX-5, Must).
C4: Folded sub-assemblies are drawn in simplified form while the member works elsewhere (SRC-22#p16, step 14, Must).
AC1: Changing a part changes every place it is used, and each place keeps its position (UC-1).
AC2: The gantry is built as one sub-assembly with two side plates from the same part, one turned 180°, and moves as a unit (SRC-22#p16, step 14) (UC-2).
AC3: An assembly of 500 parts can be turned, selected and dragged without noticeable delay (UC-2).
AC4: An assembly cannot be placed inside itself, directly or through another; the attempt is refused with the reason (UC-2).
