---
id: M-SKT-1
title: Sketch
status: active
version: 0.8.11
rev: 1
page: ARCH.2
slot: entities
order: 5
level: entity
realizes: [F-SKT-1, F-SKT-2, F-SKT-3, F-SKT-7, F-SKT-10, F-SKT-11]
hash: 9584a87a9b18
refs: [M-ASM-2]
---

F1: id: string · key — for example sketch-2
F2: attachment: Attachment — an origin plane with an optional offset, a datum plane, or the feature and persistent name of a face, with the touching point on a curved one; origin and axes follow from it and are not stored
F3: entities: list<SketchEntity> — points, lines, arcs, circles, ellipses, splines and text, each with an ID
F4: constraints: list<Constraint> — type, entity references, value or expression, driving or reference, and corner group
F5: use.mode: enum · optional — copy, linked or reference, when it comes from another sketch
F6: use.placement: Placement · optional — face, anchor, rotation and mirror of that use
F7: overlays: list<SketchUse> · optional — other sketches shown as violet reference lines
F8: lastPlane: Plane · optional — where the sketch lay last; present only while its face is lost
F9: onto: FaceReference · optional — the curved face a projected sketch is meant for
R1: source: → M-SKT-1 (0..1) — the sketch a linked or reference use follows
R2: ownerJoint: → M-ASM-2 (0..1) — set on an interface sketch
I1: When the attached face moves the sketch MUST follow it; when the face is gone the sketch MUST be flagged, not deleted
I2: Reference geometry and overlays MUST NOT form regions or be exported
I3: Links between sketches MUST NOT form a cycle
I4: A corner group MUST be stored as equal constraints plus one radius dimension
