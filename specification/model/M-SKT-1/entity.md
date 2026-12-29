---
id: M-SKT-1
title: Sketch
status: active
version: pending
rev: 7
page: ARCH.2
slot: entities
order: 5
level: entity
realizes: [F-SKT-12, F-SKT-1, F-SKT-2, F-SKT-3, F-SKT-7, F-SKT-10, F-SKT-11]
hash: 4a7fe90772ef
refs: [M-ASM-2]
---

F1: id: string · key — for example sketch-2
F2: attachment: Attachment — an origin plane with an optional offset, a datum plane, or the feature and persistent name of a face, with the touching point on a curved one; origin and axes follow from it and are not stored
F3: entities: list<SketchEntity> — points, lines, arcs, circles, ellipses, splines and text, each with an ID; a copy in a pattern also has `pattern` — the ID of its pattern, the entity it is `of`, and its `place` as two step numbers; a projected entity also has `reference: true` and `source` — the step, the path of the two faces that meet in the edge, `hole` for a hole's name, and while the source is lost `lost: true` with `part`, and the fingerprint `seen` of what the edge looked like
F4: constraints: list<Constraint> — id, type, entity references, value, driving or reference (`driving: false`, only measures), hidden mark, and where it applies: `locked` (the position that Lock position holds), `position` (the ID of the first rule of one Lock position action, which a member sees as one rule), `turned` (which of the four angles between two lines), `label` (where the label of a dimension stands, in mm from what it measures) and `from` (of a distance from the origin and of a lock: the origin at the time of making, in the sketch's axes and mm; absent for the plane's 0,0); the formula of a value stays in the formulas of the feature, by the ID of the rule; a corner group is stored as in I4
F5: use.mode: enum · optional — copy, linked or reference, when it comes from another sketch
F6: use.placement: Placement · optional — face, anchor, rotation and mirror of that use
F7: overlays: list<Overlay> · optional — references shown as violet lines: another sketch, or the shape of a library part with the part, its version, size, settings, side and whether with inner edges; each with its quarter turns, mirror, shift, whether hidden or lost, the shapes copied out of it, and the name once there is no source
F8: lastPlane: Plane · optional — where the sketch lay last; present only while its face is lost
F9: onto: FaceReference · optional — the curved face a projected sketch is meant for
F10: lastEntity: int · optional — the highest number of an entity ever given in this sketch, kept only when it is higher than the highest number present, so that the number of a removed entity is not given out again
F11: lastConstraint: int · optional — the same for constraints
F12: origin: Point2 · optional — the sketch's local origin, in its own axes and millimetres; present only when the member set one, and none means the 0,0 of the plane; it moves no entity and changes no constraint, and a rule made to the origin counts from the origin at the time of making
F13: polygons: list<Polygon> · optional — the shapes that keep their number of sides
F14: lastOverlay: int · optional — the highest number ever given to an overlay, as F10
F15: patterns: list<Pattern> · optional — each with its originals, one or two directions (angle or the line it follows, count, spacing) or a centre with count and total angle, and the places that were broken out; the formulas of the numbers stay in the formulas of the feature
F16: lastPattern: int · optional — the highest number ever given to a pattern, as F10
R1: source: → M-SKT-1 (0..1) — the sketch a linked or reference use follows
R2: ownerJoint: → M-ASM-2 (0..1) — set on an interface sketch
I1: When the attached face moves the sketch MUST follow it; when the face is gone the sketch MUST be flagged, not deleted
I2: Reference geometry and overlays MUST NOT form regions or be exported
I3: Links between sketches MUST NOT form a cycle
I4: A corner group MUST be stored as equal constraints plus one radius dimension
I5: The ID of a removed entity or constraint MUST NOT be given to another one, also after saving and opening
