---
id: F-SKT-6
title: Project model edges and part features
status: active
version: 0.4.4
rev: 1
page: FEAT.SKT
slot: features
order: 6
source: [SRC-15#p14, SRC-15#p15, SRC-15#p26, SRC-18#p18, SRC-18#p32, SRC-22#p6, SRC-27#p6, SRC-27#p8]
requires: [F-SKT-1, F-SKT-3, F-HIST-2]
hash: dc576d04ce63
refs: [UC-1, UC-2]
pins: [definition@0.12.1]
---

G1: New geometry lines up with real parts because it is taken from them, not measured.
C1: Must: copy edges and faces of any body or inserted part into the sketch as linked reference geometry (SK-4).
C2: Must: update the copied geometry when its source changes (SK-4).
C3: Should: let the member pick a part's named features, such as slots and end holes, from a list (UF-42).
C4: Must: keep copied geometry whose source is gone, marked as no longer linked.
AC1: Projecting a rail's profile onto its end face copies the profile into the sketch; with a different extrusion in its place, the copy follows (UC-1). (SRC-27#p6, step 5)
AC2: Projecting a motor's boss and its four holes gives a Ø22 circle and four holes on a 31 mm square pattern (UC-1). (SRC-27#p8, step 7)
AC3: The rail's two outer V-slots, the beam's end and the lead screw nut's mounting holes can each be picked by name and land in the sketch at their true positions (UC-2). (SRC-22#p6, step 4)
AC4: A dimension or rule can use projected geometry, and projected geometry is never counted as free (UC-1).
