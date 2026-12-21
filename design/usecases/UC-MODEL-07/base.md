---
id: UC-MODEL-07
title: Hollow a body or make a two-part case
status: active
version: 0.1.0
rev: 0
area: MODEL
maturity: draft
persona: all
serves: [F-FEAT-4, F-FEAT-7, F-FEAT-12 (S5)]
realizes: [F-FEAT-4.UC-1, F-FEAT-4.UC-2, F-FEAT-4.UC-3, F-FEAT-7.UC-1, F-FEAT-12.UC-3]
satisfies: [F-FEAT-4.AC1, F-FEAT-4.AC2, F-FEAT-4.AC4, F-FEAT-4.AC5, F-FEAT-7.AC1, F-FEAT-12.AC5]
screens: [SCR-MODEL-07, SCR-MODEL-10]
source: [SRC-19#p15, SRC-22#p10, SRC-24#p7, SRC-24#p12]
hash: da35c1fe39da
pins: [definition@0.10.2, design@0.15.10]
---

G1: Get an even wall, or two hollow halves that lock together.
P1: The part has a solid body.
T1: The member clicks Shell, Draft, Split or Two-part enclosure.
S1: For Shell, the member clicks the faces to leave open and types the wall (SCR-MODEL-07); a section view shows the wall.
S2: For Draft, the member picks the walls, the angle and the pull direction.
S3: For Split, the member picks the body and the plane, and chooses pins, dovetails or screw bosses (SCR-MODEL-10).
S4: For Two-part enclosure, the member types Wall, Split at and Lip clearance in one panel; HackCAD runs shell, split and lip.
S5: For halves that are already split, the member clicks Lip and picks the two bodies.
X1: S1 — two layers are wanted → Layers "2: outer + liner" adds Gap, Liner and Ribs.
X2: S1 — the wall is too thick → red ghost, "Wall too thick here · Try 2.4 mm", with the thin place marked.
X3: S3 — the plane misses the body → "The plane does not cross this body".
O1: The steps are in the history; the two-part enclosure is one group whose parts can be opened.
<!-- file: prose.md -->
The guided enclosure exists because the order shell, split, lip matters and novices cannot know it.
