---
id: M-SKT-1
title: Sketch
status: active
version: 0.2.0
rev: 0
page: ARCH.2
slot: entities
order: 5
level: entity
realizes: [F-SKT-1, F-SKT-2, F-SKT-3, F-SKT-7, F-SKT-10, F-SKT-11]
hash: 1be6ed24e564
---

F1: id: string · key — for example sketch-2
F2: attachment: Attachment — persistent face name or plane, plus the orientation rule and origin
F3: entities: list<SketchEntity> — points, lines, arcs, circles, ellipses, splines and text, each with an ID
F4: constraints: list<Constraint> — type, entity references, value or expression, driving or reference, and corner group
F5: use.mode: enum · optional — copy, linked or reference, when it comes from another sketch
F6: use.placement: Placement · optional — face, anchor, rotation and mirror of that use
F7: overlays: list<SketchUse> · optional — other sketches shown as violet reference lines
R1: source: → M-SKT-1 (0..1) — the sketch a linked or reference use follows
R2: ownerJoint: → M-ASM-2 (0..1) — set on an interface sketch
I1: When the attached face moves the sketch MUST follow it; when the face is gone the sketch MUST be flagged, not deleted
I2: Reference geometry and overlays MUST NOT form regions or be exported
I3: Links between sketches MUST NOT form a cycle
I4: A corner group MUST be stored as equal constraints plus one radius dimension
<!-- file: prose.md -->
Flat geometry on a plane or face, held by constraints and dimensions. It is a feature type of its own (SRC-15#p47). A constraint carries its type, what it refers to, an optional value and whether it drives or only measures; its plain-words label is generated and not stored.

A sketch can be used again elsewhere in three ways: as a Copy, which is independent; Linked, which follows its source and cannot be edited there; or as a Reference overlay, which can be snapped to but is never exported. An interface sketch belongs to a joint and shapes both parts (SRC-15#p46, SRC-15#p48).
