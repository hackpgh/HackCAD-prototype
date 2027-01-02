---
title: "Requirements: Sketching"
spec_version: 0.21.4
status: draft
updated: 2026-12-30
page_id: REQ.SKT
---

# Requirements: Sketching

### R-SKT-001 — Sketch entities and geometric rules are solved

**Requirement.** The sketch solver works on points, lines, arcs, circles and ellipses. Each has an ID that never changes, so that rules, regions and later features can refer to it. It solves thirteen kinds of geometric rule: coincident, horizontal, vertical, parallel, perpendicular, tangent, equal, symmetric, midpoint, concentric, collinear, on curve and lock. It also solves sizes: length, horizontal, vertical and shortest distance, radius, diameter and angle. The tools for placing sizes come later (R-SKT-028).

A solution meets every rule to within 1e-6 mm or 1e-6 rad. If none is found in 100 iterations, the solver says so and the geometry stays as it was. A rule given the wrong kind of items, such as Concentric on two lines, is rejected before solving. The same input always gives the same result. The tolerance and the iteration limit are assumed values; the sources give none.

**Rationale.** Everything else in the sketcher (colours, arrows, the conflict card) is only as good as the solver beneath it. Leaving geometry untouched on failure is what lets the app say "nothing changes until you choose".

**Verification.** After solving, each rule is measured on the returned geometry and lies within tolerance; a failed or rejected solve returns the input geometry.

- TC-1 (GoogleTest): Each constraint type holds after solving.
- TC-2 (GoogleTest): IDs survive solving and a round trip.
- TC-3 (GoogleTest): An impossible set leaves geometry alone.
- TC-4 (GoogleTest): Same input, same output.
- TC-5 (GoogleTest): Wrong item types are rejected.
- TC-6 (GoogleTest): Sizes are solved.

---

### R-SKT-002 — The solver reports what is still free

**Requires:** R-SKT-001

**Requirement.** After each solve the solver reports how much can still move: for the whole sketch as a number, and for each item whether it is free and in which directions. A free point counts 2, a line 4, a circle 3, an arc 5 and an ellipse 5. Each rule takes some away. A sketch is `free`, `defined` (nothing can move) or in `conflict`.

Geometry projected from other parts follows its source, so it is never counted as free. Turning a line into a construction line changes nothing about its freedom.

**Rationale.** The colours, the arrows and the sentence in the status bar all come from this one report, so they cannot contradict each other. Members see words, not this number.

**Verification.** The reported count matches the count worked out by hand for each fixture.

- TC-1 (GoogleTest): Counts for single entities.
- TC-2 (GoogleTest): A rectangle loses freedom step by step.
- TC-3 (GoogleTest): Directions of motion.
- TC-4 (GoogleTest): Projected and construction geometry.

---

### R-SKT-003 — Dragging moves geometry only where its rules allow

**Requires:** R-SKT-001, R-SKT-002

**Requirement.** When a point is dragged, the geometry follows as far as its rules allow and no further. A fully defined shape does not move. Dragging never breaks a rule, never turns an arc inside out and never produces a broken shape, as long as each step of the mouse is at most 5 mm (an assumed limit). A whole drag, from press to release, is one undo step.

**Rationale.** SRC-18 promises that "dragging never breaks rules: geometry slides only where its rules allow". The randomised test is the one SRC-15 asks for ("randomised drags stay stable").

**Verification.** Ten thousand random drags over the fixture sketches end with all rules met, finite coordinates and unchanged orientations.

- TC-1 (GoogleTest): A point on a line slides along it.
- TC-2 (GoogleTest): A defined rectangle stays.
- TC-3 (GoogleTest): Randomised drags stay stable.
- TC-4 (GoogleTest): One drag is one undo.

---

### R-SKT-004 — A 200-entity sketch solves within one frame

**Requires:** R-SKT-003

**Requirement.** Dragging in a sketch with 200 entities takes less than 16 ms per step, so it keeps up with a 60 fps screen. This holds on the slowest supported computer: 8 GB of memory, integrated graphics, about five years old. It is measured as the 95th percentile of the steps (the percentile is assumed; the source says "under 16 ms"). A benchmark runs in CI, and a change that makes it more than 10% slower fails the build.

**Rationale.** SRC-15's performance table sets the 16 ms, and SRC-29 sets the 10% rule. A sketch that lags behind the mouse feels broken to a newcomer.

**Verification.** The benchmark prints its median and 95th percentile and compares them with the budget; CI compares the median with that of the version before on the same machine (R-APP-909).

- TC-1 (GoogleTest): Solve time for 200 entities.
- TC-2 (Python unittest): A slower solver fails CI.
- TC-M1 (manual): Dragging feels immediate on the floor hardware.

---

### R-SKT-005 — A sketch attaches to a plane or to any flat face

**Requirement.** A sketch can be attached to the Top, Front or Right plane, to a datum plane, or to a flat face of any body in the project. That includes bodies of other parts and of library parts such as a rail or a motor. The sketch belongs to the part being worked on; the other part is not changed.

On a face, the sketch's origin is the face's centroid and its normal points out of the body. The X axis runs along the face's longest straight edge, in the positive direction. A face with no straight edge, such as the end of a cylinder, uses the project's X axis, or its Y axis when X is square to the face. The direction and round-face rules are assumed; SRC-15 states only "normal, X along the longest straight edge".

The attachment is stored as a reference to the face, not as a position.
A face that the project cannot name yet is refused, with the reason. An attachment by position would lie on the wrong face after the next change.

On the three origin planes the sketch is seen from the same side as in the view of that name: Top from above with X to the right, Front from the front with X to the right, Right from the right with Y to the right.

**Rationale.** A predictable origin and direction mean that the same face always gives the same sketch axes, so typed positions stay meaningful after a rebuild.

**Verification.** For each fixture face, the reported origin, normal and X axis match the values worked out by hand.

- TC-1 (GoogleTest): Origin and axes on a box face.
- TC-2 (GoogleTest): A round face.
- TC-3 (GoogleTest): A sketch on another part's face.
- TC-4 (GoogleTest): The attachment is a reference.
- TC-5 (GoogleTest): Datum and origin planes.
- TC-6 (GoogleTest): A face without a name.
- TC-7 (GoogleTest): The axes of the origin planes.

---

### R-SKT-006 — A sketch follows its face and survives losing it

**Requires:** R-SKT-005

**Requirement.** Whenever the model rebuilds, the sketch's plane is worked out again from its face, and the drawing moves with it. Inside the sketch nothing changes: every shape keeps its place relative to the sketch's origin. The face is taken as it was when the sketch was drawn: a later feature that joins material to that face or cuts into it does not move the sketch, nor what was built from it. It makes no difference which earlier step moves the face: the one the face belongs to, the sketch that one was made from, a cut between them, or a step of another part.

If the face no longer exists, the sketch is kept exactly as it was, in its last position, and marked as having lost its face. A feature after the sketch that fails does not count: the face is still there before it, so the sketch stays on it and is not marked. A banner says so and offers Pick a new face. Choosing one attaches the same drawing there, and one undo takes it back.
If the same face comes back, by an undo or because a formula gives the body a size again, the sketch lies on it again without being asked. It is never put on another face in its place: only the member chooses a new one.

**Rationale.** SRC-15 says that a sketch whose face disappears is "flagged, not deleted". Losing a drawing because of an earlier edit is exactly what makes members distrust a history.

**Verification.** The face is moved, resized and removed in turn; the sketch moves, moves, and is kept and flagged.

- TC-1 (GoogleTest): The plane follows.
- TC-2 (GoogleTest): The face disappears.
- TC-3 (Qt Test): Attach again.
- TC-4 (GoogleTest): The face returns.
- TC-5 (GoogleTest): Another face is never taken.
- TC-6 (GoogleTest): A later feature on the face.
- TC-7 (GoogleTest): A later feature fails.
- TC-8 (GoogleTest): An earlier step moves the face.

---

### R-SKT-007 — Unsuitable faces lead to an offer, not a refusal

**Requires:** R-SKT-005

**Requirement.** When Sketch is used on a face that is hard to draw on, HackCAD offers alternatives beside the click instead of refusing:

- **A narrow face.** Its shorter side is under 3 mm. On a body made in this project, a face also counts as narrow when its shorter side is under one eighth of its longer side.
- **A face turned away.** It is seen at more than 80° from straight on.
- **A curved face.**

For the first two, the Top, Front and Right planes are offered, each moved to pass through the clicked point, with the plane that faces the member best at the top. Use this face anyway is offered as well. For a curved face, the offer is the plane that touches it at the clicked point, or a projected sketch: a flat sketch that remembers the curved face its shapes will be projected onto. Closing the offer makes no sketch.

The limits of 3 mm, one eighth and 80° are assumed. The one-eighth rule leaves out inserted parts because SRC-27 step 9 sketches straight onto a long, thin rail.

**Rationale.** SRC-23 step 7 needs the offer on a cabinet's front strip, and UF-05 generalises it. A member does not need to know what a datum plane is to get past it.

**Verification.** The offer appears for each unsuitable fixture face and for none of the suitable ones.

- TC-1 (GoogleTest): Which faces are narrow.
- TC-2 (Qt Test): The cabinet strip.
- TC-3 (Qt Test): Turned away.
- TC-4 (GoogleTest): Tangent plane on a cylinder.
- TC-5 (GoogleTest): A projected sketch remembers its face.

---

### R-SKT-008 — Draw lines, arcs, circles and rectangles

**Requires:** R-SKT-001

**Requirement.** Lines are drawn from click to click and joined at their ends; a double-click, Esc or Enter stops, and so does a click on the first point, which closes the outline. Dragging from the end of a line gives an arc that continues it smoothly. An arc can be drawn from three points or from centre, start and end; a circle from its centre and a point on it. A rectangle is drawn from two corners, or from the centre while Ctrl is held or "From the centre" is ticked. It is four joined lines that stay level and upright, and a centred one stays centred.

While a shape is drawn, its sizes appear as fields. Typing replaces the mouse's value, and Tab moves to the next. A typed size becomes a dimension; a size set by the mouse stays free. A click that would give a shape of zero size makes nothing.

Any item can be turned into a dashed construction helper, which guides other geometry but makes no region. Each finished shape is one undo step; in a chain, each line is one.

The view can be moved, turned and zoomed in the middle of a shape, also with Pan and Orbit, and the shape is still there. Choosing another tool drops only what is not finished. After an undo in the middle of a chain the next line starts at the end that is left. When the sketch is seen from its side, a click would land far away, so nothing is placed and the hint bar says to turn the view.

**Rationale.** Typed sizes become dimensions because the member has said what the size must be. Sizes set by the mouse stay free, and are shown as free, so that the member decides which ones matter.

**Verification.** Scripted clicks and typed values give entities with the exact coordinates and constraints expected.

- TC-1 (Qt Test): A centred 42 × 42 rectangle.
- TC-2 (Qt Test): A chain of lines with a tangent arc.
- TC-3 (GoogleTest): Arc and circle.
- TC-4 (GoogleTest): No size, no shape.
- TC-5 (GoogleTest): Construction.
- TC-6 (GoogleTest): Undo takes back a whole shape.
- TC-7 (Qt Test): Moving the view in the middle of a shape.
- TC-8 (Qt Test): Keys and other tools in the middle of a shape.
- TC-9 (Qt Test): Undo in the middle of a chain.
- TC-10 (Qt Test): Closing a chain.
- TC-11 (Qt Test): A slot whose centres are placed with a drag.
- TC-12 (Qt Test): A sketch seen from its side.

---

### R-SKT-009 — Draw slots, polygons and ellipses

**Requires:** R-SKT-008

**Requirement.** A slot is drawn by clicking its two centres and then setting its width. It is two straight sides and two round ends around a centre line, and its length (overall) and width are dimensioned automatically. A polygon is drawn from its centre to a corner, with 3 to 64 sides (6 to begin with; the range and the starting number are assumed). Its sides always stay equal. An ellipse is drawn from its centre by dragging out the long axis and then the short one, and each axis can be typed as its full length. If the second axis comes out longer, it is the long one; nothing is refused for that.

A number of sides outside the range, or a slot shorter than it is wide, is refused with the reason beside the field.

**Rationale.** SRC-24 uses slots for bread openings, given as 30 × 6, and an ellipse for a window, given as 50 × 30. Both are full sizes, so the typed values are full sizes too.

**Verification.** Each tool's result is compared with its exact outline and its area.

- TC-1 (GoogleTest): Two bread slots.
- TC-2 (GoogleTest): A hexagon.
- TC-3 (Qt Test): The toaster window.
- TC-4 (Qt Test): Values out of range.
- TC-5 (GoogleTest): The second axis is longer.

---

### R-SKT-010 — Obvious rules are added while drawing

**Requires:** R-SKT-008

**Requirement.** While a shape is drawn, HackCAD adds the rules the member most likely means:

- A line within 3° of level or upright becomes horizontal or vertical.
- A point within 8 pixels of another point joins it. Failing that, it takes the middle of a line, or lies on a curve.
- On a sketch that lies on a face of a body, a point also joins the corners of that face, the middles of its edges, the centres of its round edges and holes, or lies on an edge.
- A point near the origin is locked there, unless another point is already near.
- A circle or an arc drawn through a point stays on it.
- An arc that continues a line becomes tangent to it.
- A line that meets another within 3° of parallel or square takes that rule, if it is not already level or upright.

Each rule's mark shows faintly during the drawing. Holding Alt turns all this off, except for the joins that hold the new shape and a chain of lines together. A rule that is already implied, or that would clash, is never added. What was there before stays where it is, unless the rule needs it to give way a little, such as when the last side of a hand-drawn outline closes it. At an interface scale of 200 % the 8 pixels are 16.

The 3° and the 8 pixels are assumed values; the sources say "drawn nearly flat".

**The body stays linked (C13).** A point that was caught at a corner is exactly on it, not nearly, so no ledge is left beside it. The edge comes into the sketch as a projected construction line, with a rule that ties the point to it. When the body changes, the point follows, as with an edge that was projected by hand; Break link ends that. An edge that nothing in the sketch uses is not kept. Only the edges of the sketch's own face count, and what was drawn in the sketch wins over them, so a crowded sketch gets few surprises. Faces that are not flat, edges of other forms, and dragging a finished point do not catch the body.

**Rationale.** Most rules in a good sketch are the obvious ones. Adding them automatically, and visibly, removes work without hiding anything.

**Verification.** Lines at 2.9° and 3.1° are drawn, with and without Alt, and the rules that were added are compared.

- TC-1 (Qt Test): Nearly level.
- TC-2 (Qt Test): Alt draws as is.
- TC-3 (GoogleTest): Order of preference.
- TC-4 (GoogleTest): Tangent and square.
- TC-5 (GoogleTest): Nothing redundant.
- TC-6 (GoogleTest): The origin.
- TC-7 (GoogleTest): Through a point.
- TC-8 (GoogleTest): The last side of an outline.
- TC-9 (Qt Test): The reach at 200 %.
- TC-10 (GoogleTest): A typed size comes first.
- TC-11 (GoogleTest and Qt Test): The corners of the body.
- TC-12 (GoogleTest): Only what is meant.
- TC-13 (GoogleTest): The body changes, and no ledge.

---

### R-SKT-011 — Closed outlines become regions

**Requires:** R-SKT-008

**Requirement.** Whenever lines and curves close up, the enclosed area shades to show that it can be pushed or pulled into a solid. The ends must meet exactly (within 1e-6 mm, an assumed tolerance), which joined ends always do. The smallest closed areas count: a line across a rectangle gives two, and two circles that cut each other give three. A shape inside another is a hole in the outer one and a region of its own. Construction lines never bound a region.

A region's name comes from the items around it, so a solid made from it still finds it after sizes change. An outline that crosses itself gives no region. The crossing is circled, and the hint bar says "This outline crosses itself here" as soon as no shape is being drawn. The areas follow from the curves of the sketch alone, so the sketch solver finds them, without the geometry kernel.

**Rationale.** Shading is the member's only sign that a shape is closed. Saying where an outline crosses itself replaces the usual guesswork about why the extrude will not work.

**Verification.** The region count, areas and names of each fixture sketch match the expected values.

- TC-1 (GoogleTest): Plate with a hole.
- TC-2 (GoogleTest): Names are stable.
- TC-3 (Qt Test): Shading follows the outline.
- TC-4 (Qt Test): A bow tie.
- TC-5 (GoogleTest): Curves that cut each other.

---

### R-SKT-012 — Splines and rounded sketch corners

**Requires:** R-SKT-008, R-SKT-011

**Requirement.** A spline is a smooth curve through the points that are clicked; a double-click or Enter ends it. A click on the first point closes it. It passes exactly through each point, has no sudden change in curvature, and can be made tangent to a line at its end. Its points can be dimensioned like any others, and points can be added or removed. Where it joins a line or arc in almost the same direction, it becomes tangent by itself.

Fillet rounds one corner where two lines or arcs meet, with a typed radius that becomes a dimension. The original corner stays as a construction point, so a size measured to the corner keeps its meaning: the length of a side becomes the distance to that point. If the radius is too big, the largest one that fits is shown and nothing is made.

**Rationale.** The spline is for trim lines and other organic curves (SRC-24 step 9). Keeping the corner point stops a fillet from silently changing the width of a part.

**Verification.** A spline is sampled for its points and curvature, and a filleted corner for tangency and radius.

- TC-1 (GoogleTest): A spline goes through its points.
- TC-2 (GoogleTest): Tangent at the end.
- TC-3 (GoogleTest): Add and remove points.
- TC-4 (GoogleTest): Fillet keeps the corner.
- TC-5 (Qt Test): Too large.
- TC-6 (GoogleTest): A length goes to the corner.
- TC-7 (Qt Test): A closed spline.
- TC-8 (GoogleTest): A spline that meets a line becomes tangent by itself.

---

### R-SKT-013 — Offset, trim and extend

**Requires:** R-SKT-008, R-SKT-011

**Requirement.** Offset makes a parallel copy of selected curves at a typed distance: positive goes outward, negative inward. The copy stays linked by one Offset dimension, so it keeps its distance when the original changes. This also works on an outline projected from another part, such as a case drawn 10 mm around a board. Inward, short segments disappear as they shrink to nothing. An offset that would leave nothing is refused with the largest distance that works.

Trim removes the pieces of curves that the pointer passes over, each up to the nearest crossings, while T is held or the tool is on. With Shift it extends a curve to the next one instead. A line whose middle goes stays as two pieces, and a circle becomes an arc. Rules that no longer make sense are removed, and the hint bar says how many.

The number of what was removed is never used again, because the names of regions are made of these numbers. The sketch keeps the highest number it has given out, as soon as that says more than the entities that are left. Files written before this open as they are.

**Rationale.** Offsets build rims, walls and clearances in SRC-19 and SRC-22, and they are only useful if they stay linked. Saying how many rules a trim removed keeps the promise that nothing changes silently.

**Verification.** Offsets are compared with exact parallel outlines, and trimmed sketches with the expected entities and rules.

- TC-1 (GoogleTest): A 6 mm rim inside a plate.
- TC-2 (GoogleTest): A case around a board.
- TC-3 (GoogleTest): Too far inward.
- TC-4 (Qt Test): Trim and extend.
- TC-5 (Qt Test): Rules after a trim.
- TC-6 (GoogleTest): What a trim leaves.
- TC-7 (GoogleTest): IDs are not used again.
- TC-8 (Qt Test): One drag, one step.

---

### R-SKT-014 — Mirrored and patterned shapes follow the original

**Requires:** R-SKT-008

**Requirement.** Mirror makes a matching copy of the selected items on the other side of a line. Symmetric rules hold the two together, so a change to either side changes both. What ends on the line is used by both sides, so half an outline and its image close. A pattern repeats items in a row, in a grid, or around a centre. The count includes the original and can be 1 to 1000 (an assumed limit). A grid has at most 1000 places in all, and the copies of a pattern are at most 10 000 shapes together. A circular pattern spreads its copies evenly over the given angle, a full circle to start with.

Copies follow the original and are not free on their own: when the original is fully defined, the whole sketch can be. The pattern shows its count as "× 4", and the count and spacing can be parameters. Break link makes one copy independent.

A copy can be used like any other shape: it bounds regions, can be measured and can be named by a rule. It follows its original only, so a rule or a drag never pulls it, and what a rule ties to it moves along. When the count changes, the copies that remain keep their IDs. When an original is removed, its copies go too. Text and copies cannot be repeated.

**Rationale.** The router table's second T-track slot (SRC-20 step 6) is a mirror, and the sketch must turn black after it. That only works when copies add no freedom.

**Verification.** The original is edited and the copies' coordinates are compared with the exact reflection or step.

- TC-1 (GoogleTest): The second slot.
- TC-2 (GoogleTest): A grid of holes.
- TC-3 (GoogleTest): A bolt circle.
- TC-4 (Qt Test): Count from a parameter.
- TC-5 (GoogleTest): Break one link.
- TC-6 (GoogleTest): Half an outline.

---

### R-SKT-015 — Enter and leave sketch mode

**Requires:** R-SKT-005

**Requirement.** Select a face or a plane and press S or click Sketch. The camera turns to look straight at it within 400 ms (an assumed time), with the sketch's X axis to the right. If the computer is set to reduce motion it jumps there at once. A grid in the project's units appears, and the sketch tools replace the model tools. With nothing selected, the hint bar asks for a face or a plane.

Finish sketch stands at the right end of the toolbar, apart from the tools. Enter does the same when no tool or field is in use. Esc first stops the tool and then clears the selection; only when neither is active does it finish the sketch. The camera goes back to where it was. A sketch left with nothing in it is removed.

Letter keys have their sketch meaning only while a sketch is open: C is Circle here and Chamfer outside.

**Rationale.** Pressing Esc twice too often must not end a sketch by surprise, so it goes one step at a time, in the order of SRC-16's rules. Removing empty sketches keeps the history free of accidents.

**Verification.** A scripted session enters, draws and leaves by each route, and the toolbar, camera and document state are read after each.

- TC-1 (Qt Test): In and out.
- TC-2 (Qt Test): The camera faces the plane.
- TC-3 (Qt Test): Esc goes one step at a time.
- TC-4 (Qt Test): Enter belongs to the field first.
- TC-5 (Qt Test): Nothing drawn, nothing kept.
- TC-6 (Qt Test): Shared keys.

---

### R-SKT-016 — The sketch shows free, defined and in conflict

**Requires:** R-SKT-002, R-SKT-015

**Requirement.** Lines that can still move are blue with open handles. Lines that cannot are black (white on a dark background) with solid handles. Items in a clash are red with a warning triangle. Geometry projected from other parts is drawn in dashed blue with a link mark, and construction lines in thin dashes. The picture changes as soon as the sketch is solved. While rules clash, the hint bar names them and asks to remove one.

Every state has a shape as well as a colour, and the colours keep a contrast of at least 3:1 in every theme, so the sketch also reads in greyscale or for someone who is colour-blind.

**Rationale.** SRC-27 shows projected geometry in dashed blue, while plain blue means free; the dashes and the link mark keep the two apart. SRC-15 asks for colour-blind-safe colours.

**Verification.** State item names are read after each edit, and a greyscale capture keeps the states apart.

- TC-1 (Qt Test): Blue becomes black.
- TC-2 (Qt Test): Taking a rule away.
- TC-3 (Qt Test): Conflict and projected styles.
- TC-4 (GoogleTest): Contrast in every theme.
- TC-5 (Qt Test): The hint names the rules that fight.
- TC-M1 (manual): Readable without colour.

---

### R-SKT-017 — Every rule is listed in plain words

**Requires:** R-SKT-001, R-SKT-016

**Requirement.** The right panel lists every rule of the sketch as a sentence, such as "Top edge is horizontal" or "Left edge and right edge are parallel". The edges of a rectangle are called top, bottom, left and right; other items are called by their kind and order, such as "Line 2" or "Circle 1", until the member gives them a name.

Select something and the list shows only its rules. Hovering a row lights up what the rule ties together. The bin removes the rule, as Delete does, and one undo brings it back. The sentences come from templates, so they can be translated.

**Rationale.** SRC-18 calls not knowing which rules exist the members' biggest problem with FreeCAD. A sentence with names in it answers that; an icon with an index number does not.

**Verification.** The sentences of a sketch holding every constraint type are compared with the expected list.

- TC-1 (GoogleTest): A sentence for each rule.
- TC-2 (Qt Test): The list follows the selection.
- TC-3 (Qt Test): Remove and undo.

---

### R-SKT-018 — Rule marks beside the geometry can be filtered and hidden

**Requires:** R-SKT-017

**Requirement.** Each rule has a small mark beside what it belongs to: ● coincident, — horizontal, | vertical, ∥ parallel, ⊥ perpendicular, ◠ tangent, = equal, ↔ symmetric, △ midpoint, ◎ concentric, ═ collinear, • on curve and 🔒 lock. Members of one equal set share a letter (=A). Hover a mark to see what it ties together, click it to select the rule, and press Delete to remove it.

A busy sketch can be quietened in the hint bar. Show all shows everything, Show dimensions hides the marks, and Show none hides marks and sizes. The eye beside a rule in the list hides just that mark. Hiding never removes a rule, and the marks of a clash are always shown. A hidden mark is saved with the sketch; the choice of filter belongs to the member.

**Rationale.** The marks answer "which rules exist" right where the question comes up. The filter exists because the same marks clutter a finished sketch.

**Verification.** The visible glyph items are counted for each filter, and the sketch is solved with them hidden.

- TC-1 (Qt Test): One mark per rule.
- TC-2 (Qt Test): The three filters.
- TC-3 (Qt Test): Hide one mark.
- TC-4 (Qt Test): Work on the mark itself.
- TC-5 (Qt Test): The filter belongs to the member.

---

### R-SKT-019 — Only the rules that fit the selection are offered

**Requires:** R-SKT-001, R-SKT-010

**Requirement.** Select some items and press Space: a short list shows only the rules that can apply, with the most likely first. "Most likely" means that the geometry is already closest to it, so two almost parallel lines offer Parallel at the top. Rules already in force are left out.

Which selection suits which rule:

| Rule | Select | Key |
|---|---|---|
| Coincident | 2 points, or a point and a line | Shift+C |
| Horizontal, Vertical | a line, or 2 points | Shift+H, Shift+V |
| Parallel, Perpendicular | 2 lines | Shift+P, Shift+L |
| Collinear | 2 lines | none |
| Tangent | a line and an arc or circle, or 2 arcs or circles | Shift+T |
| Equal | 2 or more lines, or 2 or more arcs or circles | Shift+E |
| Symmetric | 2 points or items, then a line | Shift+S |
| Midpoint | a point and a line | Shift+M |
| Concentric | 2 arcs or circles | Shift+O |
| On curve | a point and a curve | none |
| Lock | a point, or the whole sketch | Shift+K |
| Construction | anything | Shift+X, or X |

In the Constrain menu, rules that do not fit are grey and say what to select. Pressing a key with the wrong items changes nothing, and the hint bar says what is needed.

**Rationale.** The table is SRC-18's. Recognising a rule in a short list is easier than remembering its name, and an ordered list makes the usual answer one key away.

**Verification.** The offered list is compared with the table for each combination of up to three items.

- TC-1 (GoogleTest): The table holds.
- TC-2 (GoogleTest): Likeliest first, none repeated.
- TC-3 (Qt Test): Space and Enter.
- TC-4 (Qt Test): Keys.
- TC-5 (Qt Test): The grey entries explain.

---

### R-SKT-020 — Arrows show how free geometry can move

**Requires:** R-SKT-002, R-SKT-016

**Requirement.** Select something blue and arrows show where it can still go. A rectangle with no position shows arrows in four directions. A rectangle that is held in place and has its width but no height shows one up-down arrow on its top edge. Something that can turn shows a curved arrow. A fully defined item shows none.

The arrows change as rules are added. They keep the same size at any zoom, and they are signs, not handles: a click goes to the geometry below them.

**Rationale.** The two rectangles are SRC-18's own examples. Seeing the direction tells the member what kind of size or rule is missing.

**Verification.** The arrow items of the two rectangles in SRC-18 are read and compared.

- TC-1 (Qt Test): A floating rectangle.
- TC-2 (Qt Test): Only the height is free.
- TC-3 (Qt Test): Nothing free.
- TC-4 (Qt Test): Arrows are not in the way.
- TC-5 (Qt Test): A line that can turn.

---

### R-SKT-021 — The status bar names what is missing

**Requires:** R-SKT-002

**Requirement.** While a sketch is open, the status bar says what is missing, in words: "2 things free: height, position". A position counts as one thing even though it has two directions; when only one is free, it says "horizontal position" or "vertical position". Sizes come before the position. With several shapes the item is named too, as in "Circle 2 diameter". At most three are named, followed by "and 4 more" (the limit of three is assumed).

When nothing is free it reads "Fully defined", and in a clash "Two rules disagree". Clicking the text highlights the free items.

A sketch that is partly free can be used for an extrude or any other feature, with no warning in the way.

**Rationale.** "Width" and "position" are things a member can add. A count of degrees of freedom is not. A partly free sketch is normal while designing, so it must not block the next step.

**Verification.** The sentence is compared for each step from a free to a defined rectangle.

- TC-1 (GoogleTest): From free to defined.
- TC-2 (GoogleTest): Several shapes.
- TC-3 (Qt Test): Click to find them.
- TC-4 (Qt Test): Extrude a free sketch.

---

### R-SKT-022 — Lock position in one step

**Requires:** R-SKT-002

**Requirement.** Right-click a sketch or a shape and choose Lock position. The shape stays exactly where it is and can no longer drift; if it could still turn, that is fixed too. It is pinned to the sketch's origin, or to a point projected from the model if one is selected with it. Sizes are not touched, so a width that was free is still free.

This is one row in the rule list ("Position is locked to the origin") and one undo step. If the position is already settled, the command is grey and says "Already in place".

**Rationale.** SRC-18: "Most sketches only need that, plus the sizes you care about." One command replaces two position dimensions that a beginner would not think of.

**Verification.** A floating, sized rectangle is `defined` after one Lock position, and unchanged in place.

- TC-1 (GoogleTest): Defined in one step.
- TC-2 (GoogleTest): Sizes stay free.
- TC-3 (GoogleTest): To a projected hole.
- TC-4 (GoogleTest): A shape that can turn.
- TC-5 (Qt Test): Already in place.

---

### R-SKT-023 — A clash is explained before anything changes

**Requires:** R-SKT-001, R-SKT-017

**Requirement.** When a new size or rule cannot hold together with the ones already there, HackCAD finds the smallest group that disagrees and says so in one sentence with both values: "Width is 50, but the two halves are 30 + 30 = 60". For rules without a chain of lengths it reads, for example, "Line 1 is horizontal, but Line 1 and Line 2 are perpendicular and Line 2 is horizontal".

Nothing in the sketch has changed at this point. The items are marked red, a card opens beside them, and the new rule waits in the card and as a row in the list; the document never holds it. The view can still be turned and zoomed. Esc is the same as keeping the old value, and saving the project leaves the waiting rule out.

**Rationale.** SRC-15 states it plainly: "HackCAD never blocks silently" and "Nothing changes until one is chosen". The smallest group matters, because a list of every rule in the sketch explains nothing. Sometimes no single rule makes room, for example when an upright side of a rectangle is to be level; then the sentence names what stands against the new rule, and the card names everything that has to go.

**Time.** The card opens as soon as the sentence, the rules and the first way out are found; the other ways are looked for on a copy of the model beside the window, which the card says in small grey letters until they come, and the window does not wait for them. The ways a card ends with are the same, in the same order, as when they were all found before the card opened. Over 440 random wishes on 11 sketches of 200 shapes (a fixed seed, the same on every system), 261 are clashes. Measured with `sketch_clash_wishes` after #177: the card with its first way takes 20 ms at the median and 83 ms on average, 8 clashes take over 0.5 s, 2 over 1 s and 1 over 3 s, the slowest 4.7 s; all the ways are there 85 ms after the clash at the median, 9.5 s at the slowest. C8 is therefore met on average and not for the slowest clash, a frame of 544 rules whose whole solve, before any way is looked for, takes about 3 s by itself and cannot yet be cut short. The 8 slow clashes are named in the tests (`wishes::SLOW`, TC-5), which fail when another clash takes more than 1 s, one of them more than 3 s that did not before, or the average passes 0.2 s in an optimised build; on a computer slower than the Mac where these times were measured, each limit is multiplied by how many times slower it runs a fixed piece of work. Issue #177 stays open for the slowest.

**Verification.** The document's hash is the same before the clash and while the card is open.

- TC-1 (GoogleTest): The two halves.
- TC-2 (GoogleTest): A clash of directions.
- TC-3 (Qt Test): The card opens and Esc keeps the old.
- TC-4 (GoogleTest): Saving with the card open.
- TC-5 (GoogleTest): Time of the clashes of the test sketches.
- TC-6 (Qt Test): The waiting rule is a row of the list.
- TC-7 (GoogleTest, Qt Test): The first way at once, the others beside the window.

---

### R-SKT-024 — Three ways out of a clash

**Requires:** R-SKT-023

**Requirement.** The card offers up to three ways out, and each button says what it does:

- **Keep new** adds the new value and removes one clashing rule, which is named: "Keep 50 · removes: right half is 30". The most recent rule is proposed, and another can be picked. Where no single rule makes room, the button names each one that goes.
- **Keep old** drops the new value, or puts the former one back.
- **Make it a reference** keeps the number on show in grey brackets, such as (60), but enforces nothing. It is offered for sizes only.

Hovering a button previews the result. The choice is one undo step, back to the sketch before the clash.

Every way is solved before it is offered, so a way that is chosen cannot fail. Each clash offers at least one way, and at most 12 ways are tried; the others stay behind "Remove another rule instead". Where one way needs several rules to go, the button names every one of them.

**A way that has to move far (#220).** Where a rule going would let a large part of the sketch move far, such as a side of a triangle made shorter than the other two allow, with a chain of shapes behind it, the quick look does not find that it then holds. When no way out is found at all, each rule is therefore tried again alone with the patient solver, so that every clash that names its rules still offers one.

**Rationale.** The three choices are SRC-15's. Naming the rule that will be removed matters most, because a rule that vanishes unseen is the very problem the card exists to solve.

**Verification.** Each choice is applied to the same clash, and the constraints and geometry are compared.

- TC-1 (GoogleTest): Keep new.
- TC-2 (GoogleTest): Keep old.
- TC-3 (GoogleTest): Make it a reference.
- TC-4 (Qt Test): Preview and undo.
- TC-5 (Qt Test): No reference for a rule without a number.
- TC-6 (GoogleTest): Every way out is solved.

---

### R-SKT-025 — Rules that are already implied are dropped

**Requires:** R-SKT-023

**Requirement.** A rule that is already true because of the others, such as a second horizontal rule on a level line, is not added. A note in the hint bar says so for at least 4 seconds (an assumed time): "Line 1 is horizontal already, so this rule wasn't added". There is nothing to undo, because nothing changed.

A size that the others already fix is kept as a reference in grey brackets, because the member evidently wants to see it.

**Rationale.** Redundant rules are harmless until a later edit, when they turn into baffling clashes. SRC-23 step 7 shows the case of the implied size: the rear height (4.96).

**Verification.** The constraint count and the undo stack are unchanged after an implied rule.

- TC-1 (Qt Test): Horizontal twice.
- TC-2 (GoogleTest): Implied through others.
- TC-3 (GoogleTest): An implied size.

---

### R-SKT-026 — Project edges and faces into a sketch, linked

**Requires:** R-SKT-002, R-SKT-005

**Requirement.** Project copies edges into the sketch from any body in the project: a single edge, or all the edges of a face. They arrive at their true position, seen square to the sketch. Lines stay lines and circles stay circles; a tilted circle becomes an ellipse. Any other curve, such as a part of a tilted circle, becomes a spline through 17 points, which is close and not exact. An edge that is seen from its end becomes a point.

Each copied edge stays linked to its source. When the source part changes, the copy changes before the sketch is solved, and everything measured from it follows. The copy also changes when the source stays and the face that the sketch lies on moves. Projected lines cannot be dragged and never count as free. They can close a region, so a projected hole becomes a hole. Of a face, edges that lie above each other come once. Projecting the same edge twice does nothing, and an edge that was built from this very sketch is refused with that reason.

A cut made from the sketch often takes away the very edge the sketch holds on to. The link is not lost by that: the edge is looked for in the body as it was before the sketch (C10).

**Rationale.** SRC-27 sizes an end plate from a rail and a shelf from a motor this way: "the motor's own holes become the shelf's holes, so they line up by design."

**Verification.** Projected coordinates equal the exact projection before and after the source changes.

- TC-1 (GoogleTest): A motor's boss and holes.
- TC-2 (GoogleTest): Follow a change.
- TC-3 (GoogleTest): Fixed, and never free.
- TC-4 (GoogleTest): A projected hole is a hole.
- TC-5 (GoogleTest): Twice, and in a circle.
- TC-6 (GoogleTest): A tilted circle.
- TC-7 (GoogleTest): An upright side, a pipe and a post.
- TC-8 (GoogleTest): The sketch cuts its own edge away.
- TC-9 (GoogleTest): The plane moves, the source does not.

---

### R-SKT-027 — Projected geometry outlives its source

**Requires:** R-SKT-026

**Requirement.** If the part or edge behind a projected line disappears, the line stays where it was. It is drawn in grey dashes with a broken-link mark, and the hint bar says "1 projected edge lost its source". Everything measured from it still holds.

There are two repairs. Pick a new source links it to another edge, and keeps the rules on it when the new edge is of the same kind. Break link makes it an ordinary line, locked where it is.

HackCAD never guesses. An edge that was divided in two, or that is a circle now and was a line, counts as lost. When the source is back, by an undo or another size, the link is whole again by itself.

A source can also move further than the rules allow, as when a line of fixed length is tied to two edges that move apart. Then the drawn shapes stay where they are, no rule goes, and the sketch is shown as one whose rules disagree.

**Rationale.** Swapping a motor for another model must not tear a sketch apart. Keeping the last position gives the member something to repair.

**Verification.** The source is deleted, and each of the two repairs leaves the sketch `defined`.

- TC-1 (Qt Test): The motor is deleted.
- TC-2 (GoogleTest): Pick a new source.
- TC-3 (GoogleTest): Break the link.
- TC-4 (GoogleTest): Renumbered, divided, of another kind, and back.
- TC-5 (GoogleTest): Rules that cannot follow.

---

### R-SKT-028 — One Dimension tool picks the kind from the clicks

**Requires:** R-SKT-019, R-PRM-006

**Requirement.** There is one Dimension tool (D). HackCAD works out the kind from what is clicked and where the mouse goes:

| Click | Result |
|---|---|
| A line | its length; with the mouse above or below, the horizontal extent; left or right, the vertical extent |
| 2 points | the direct, horizontal or vertical distance, by the same rule |
| A point and a line, or 2 parallel lines | the shortest distance |
| A circle | its diameter (Ø) |
| An arc | its radius (R) |
| 2 lines that are not parallel | the angle |
| A line, then A | the angle to the horizontal |
| An arc, then L | the length along the arc |

For a slanted line, "above or below" means outside the line's bounding box; inside it, the true length is given. A right-click switches R and Ø. A ghost shows what would be placed and its present value. After the click the value can be typed; Enter alone keeps the present value. Offsets and patterns bring their own dimensions (R-SKT-013, R-SKT-014). Sizes must be more than 0. If the two items have no dimension in common, the hint bar says what to click instead.

**Rationale.** The table follows SRC-18. One tool means that the member does not have to know the name of a dimension to place it.

The field is the one value field of the app (R-PRM-006): "2 1/2 in", "=width/2" and a bare number in the unit of the project all arrive, and a text that is wrong keeps the field open with the reason under it.

**Verification.** Each pick in the reference guide's table gives its dimension with the right value.

- TC-1 (GoogleTest): Every row of the table.
- TC-2 (Qt Test): Angle to the axis and arc length.
- TC-3 (Qt Test): Ghost, switch and value.
- TC-4 (Qt Test): Nothing in common.
- TC-5 (GoogleTest): Sizes above zero.
- TC-6 (Qt Test): Names, formulas and units in the field.

---

### R-SKT-029 — All four angles are shown before one is placed

**Requires:** R-SKT-028

**Requirement.** Two lines that meet make four angles. For a 105° corner they are 105° inside, 255° outside, and 75° on either side. All four are shown before anything is placed, and the one under the mouse is bold. A click places that one. This also works for lines that would only meet if they were longer.

The dimension stays with the angle that was chosen. To change it later, right-click it and choose Flip to 75° or Flip to 255°; the number changes and nothing moves. Angles are typed in degrees and may be formulas such as 90 + tilt. They must lie between 0° and 360°.

**Rationale.** SRC-18: "Angles are where members most often get the 'wrong' angle (75° instead of 105°), so HackCAD shows all four choices before you commit."

**Verification.** At a 105° corner the four labels, the placed value and the geometry after a flip are read.

- TC-1 (Qt Test): Four candidates.
- TC-2 (Qt Test): The choice is kept.
- TC-3 (GoogleTest): Flip moves nothing.
- TC-4 (GoogleTest): Lines that do not touch.

---

### R-SKT-030 — Distances to a slot go to its centre line

**Requires:** R-SKT-009, R-SKT-028

**Requirement.** A distance to a slot goes to its centre line, because that is the number a maker knows: where the middle of the track goes. The same holds for a rectangle that runs right across a face from edge to edge, as a T-track slot does. The centre line shows dashed while the distance is placed.

While a slot is being drawn, the fields come in that order: first the width, then the distance from the nearest edge to the centre line. To measure to an edge of the slot instead, select that edge before starting the tool, or hold Ctrl while clicking on it.

The sources say "unless you pick an edge". How an edge is told apart from the slot (selected first, or Ctrl within 4 pixels) is assumed.

**Rationale.** UF-23 is a Must. In SRC-20's review, members had to work out half the slot's width by hand.

**Verification.** The T-track slot of SRC-20 is dimensioned with two typed values, and its edges are where the arithmetic puts them.

- TC-1 (Qt Test): The T-track slot.
- TC-2 (Qt Test): A Slot shape.
- TC-3 (GoogleTest): To the edge on purpose.
- TC-4 (GoogleTest): An ordinary rectangle.

---

### R-SKT-031 — Driving and reference dimensions

**Requires:** R-SKT-024, R-SKT-025, R-SKT-028

**Requirement.** A dimension either drives the sketch or only measures it. A driving one is black and can be edited with a double-click. One from a parameter is purple and shows the name and the number, such as height = 105. One from a formula is purple with its result. A reference is grey and in brackets, such as (4.96); it follows the geometry and cannot be typed. A dimension in a clash is red with a warning triangle.

The right-click menu turns one kind into the other. A reference made driving keeps its present number; if that cannot hold together with the other rules, the conflict card opens. While something is dragged, the values that change are shown live.

A size that the other sizes already give is placed as a reference at once, with a note in the hint bar that says so; Make driving on its menu is one choice and one undo step.

**Rationale.** SRC-23 step 7 shows why references matter: the member sets the slope, and the rear height (4.96) is what follows from it.

**Verification.** One sketch with all five states is read for its colours, its text and what each state enforces.

- TC-1 (Qt Test): The control pod's side.
- TC-2 (Qt Test): All five looks.
- TC-3 (Qt Test): Editing in place.
- TC-4 (GoogleTest): Change the kind.
- TC-5 (Qt Test): A size that follows from the others.

---

### R-SKT-032 — Dimensions are laid out like a technical drawing

**Requires:** R-SKT-028

**Requirement.** Dimensions look as they do on a drawing, in thin slate lines that are quieter than the sketch.

- **Widths, heights and lengths** stand outside the shape. Extension lines start just clear of it and run a little past the dimension line, which has an arrow at each end. Further dimensions step outwards, the shortest nearest to the shape.
- **A radius** has a small centre mark, dashed lines to where the arc meets the straight edges, and a leader through the arc to a label outside.
- **A diameter** has a leader through the centre to a label outside.
- **An angle** is an arc with arrows, and its label stands in the angle.

Text is always horizontal; beside an upright dimension line it stands 4 px clear of it. No label covers the shape or another label. Equal corners or holes are dimensioned once. A label dragged elsewhere stays there.

The exact distances are assumed, at 100% scale: 3 px clear, 6 px past, the first line 28 px out, the next ones 22 px apart, and arrows outside below 40 px. The 12 px text on a halo is from SRC-16. As built (#25), the lines take the colour of the sketch's defined lines at 70 % opacity, a slate in the light theme; Standard text stands on a 3 px white halo, and Guided keeps its pills (R-SKT-033).

**Rationale.** The rules come from SRC-15's "Dimension display" and SRC-18's table. A sketch that reads like a drawing teaches members to read drawings.

**Verification.** A layout of twenty dimensions is checked for overlaps, tier distances and the position of every extension line.

- TC-1 (Qt Test): Tiers and extension lines.
- TC-2 (Qt Test): Text direction.
- TC-3 (Qt Test): Radius, diameter and angle.
- TC-4 (Qt Test): No overlaps.
- TC-5 (Qt Test): Quiet lines, and a moved label.

---

### R-SKT-033 — Guided and Standard dimension labels

**Requires:** R-SKT-031, R-SKT-032

**Requirement.** There are two ways to label the same dimensions. Guided, for new members, uses highlighted pills with the name and the number ("r_corner = R12"), puts the group letter at the arc's centre, and marks the other equal corners "= A". Standard is plain drafting text: "R12", or "2X R30" for two equal features; names appear on hover. Lines, arrows and positions are the same in both, so switching moves nothing.

The Dimensions switch is a small Guided · Standard pair in the hint bar under the viewport, after the switch of the marks, shown while a sketch is open. One sketch is open at a time; the choice applies to it at once and to every sketch opened afterwards. The choice belongs to the member, not to the project. It starts as Guided when guided mode is on and as Standard when it is off, and follows guided mode until the member chooses. Hovering an = A tag, or the dimension itself, lights up the whole group. Drawings and exports always use Standard.

**Rationale.** Beginners need to see where a number comes from; experienced members find the same information in the way. Because only the labels differ, two people can look at one sketch and mean the same thing.

**Verification.** The same sketch is read in both styles, and its exported label set is compared with the Standard one.

- TC-1 (Qt Test): One corner group in two styles.
- TC-2 (Qt Test): Nothing moves.
- TC-3 (Qt Test): Per member.
- TC-4 (Qt Test): Hover.
- TC-5 (Qt Test): Exports are Standard.

---

### R-SKT-034 — Corner groups: one value for many corners

**Requires:** R-SKT-012, R-SKT-017, R-PRM-006

**Requirement.** The corners of a closed shape are held in groups. A group has a letter, a type and one value, and its corners always share them. The type is Round, Chamfer (the same distance off both sides) or Sharp, which is the same as 0. The value can be a number, a parameter or a formula.

For a shape with four corners there are five ways to group: all the same, top and bottom, left and right, diagonals, or each on its own. Other shapes have the first and the last. A new group starts with the value of the group it came from, so nothing moves until a new value is typed. A corner that joins a group takes over its value. Letters stay with their groups.

The shape's width and height do not change when its corners do. In the rule list a group is one line: "Corners A (top) equal · R = r_corner", or "· chamfer = 2" for a chamfer; the arcs, tangents and equal rules that hold its corners are not listed apart. A group is kept as one radius dimension and equal rules from its first corner to the others; a chamfer is measured as the radius of a construction arc about its corner point, so that it too has a radius to be equal to. Each change is one undo step.

When the width, the height or the size of a group changes, by typing or by a parameter, every corner keeps its own arc or chamfer. A body that was made from the outline finds it again and follows. When the corners then need a whole side, the outline has one side less and the body cannot follow; its reason says that the corners are larger than fits. The body comes back when there is room again.

**Rationale.** SRC-18 notes that a group is only an equal rule plus one radius, "so the constraint list and solver need nothing new". Starting a new group at the old value lets the member explore groupings without damage.

**Verification.** The handheld outline of SRC-18 is built step by step, and its radii, letters and overall size are read after each step.

- TC-1 (GoogleTest): The handheld outline.
- TC-2 (GoogleTest): The three types.
- TC-3 (GoogleTest): Other shapes.
- TC-4 (Qt Test): The rule list.
- TC-5 (GoogleTest): Undo.
- TC-6 (GoogleTest): A body follows a parameter.
- TC-7 (GoogleTest): No room for the corners, and room again.
- TC-8 (GoogleTest): Any size, and a hole on a corner.

---

### R-SKT-035 — The Corners panel and the corner badges

**Requires:** R-SKT-034, R-SKT-033

**Requirement.** Selecting a closed shape opens the Corners panel. It shows a small map of the shape with one button per corner, carrying the letter and colour of its group: A is blue and B is green, and further groups are orange, purple, brown and dark red. While the shape is selected and no tool is active, the corners in the viewport carry the same letters as small badges just outside them, and everything below works on both. The panel stands in the Properties above the rules.

- Alt-click a corner, or click it and choose Own value, to break it out of its group.
- Shift-click two or more corners and choose Make equal to join them to the first one's group.
- Drag a corner onto another group's letter to move it there.

Each group has one row with its type and value. Only one corner of a group shows the size; the others show that they are equal. An outline that is not closed shows "Close this outline to set its corners". Every button can be reached and read without a mouse or a view of the screen.

**Rationale.** The map answers "which corner is that?" when the shape in the viewport is turned or large. The same actions on the badges let the member keep their eyes on the part.

**Verification.** The steps of SRC-18's worked example are played on the map and again on the badges, with the same result.

- TC-1 (Qt Test): SRC-18's steps on the map.
- TC-2 (Qt Test): The same on the badges.
- TC-3 (Qt Test): One size per group.
- TC-4 (Qt Test): Open outlines and circles.
- TC-5 (Qt Test): With the keyboard.

---

### R-SKT-036 — A corner that is too large names the largest that fits

**Requires:** R-SKT-034

**Requirement.** Two corners on one side cannot take up more than the side's length. When a value is too large, the corners and the side turn red, the field says "Too large: the corners take more than their side", and the panel offers the largest value that fits, for example "Largest that fits: 52.5" for two equal corners on a 105 mm side. Clicking it fills it in. The former value stays in force until then.

A round of radius r takes r / tan(θ/2) off each side of a corner with the inside angle θ, which is simply r at a square corner; a chamfer takes its distance. The largest value allows for this and for the values of the other groups, and is rounded down so that it always fits. If a later change makes the shape smaller than its corners allow, the change is kept and the corner group is marked instead.

**Rationale.** The example of 60 mm corners on a 105 mm side is SRC-18's. A number that works is more useful than "invalid radius". Keeping the later change follows SRC-15: an edit is never blocked by what depends on it.

**Verification.** For each fixture shape the proposed value is accepted, and a value one display step larger is refused.

- TC-1 (Qt Test): 60 on a side of 105.
- TC-2 (GoogleTest): Another group on the same side.
- TC-3 (GoogleTest): Corners that are not square.
- TC-4 (GoogleTest): The shape shrinks later.

---

### R-SKT-037 — Pick a part's named features to project

**Requires:** R-SKT-026

**Requirement.** Project ▸ From part lists the named features of a part, so that the right slot or hole can be chosen by name. For a library part the names come from the library, such as "Outer V-slot, left" or "Mounting holes". For a part made in the project, they are its holes, slots and patterns and anything the member has named.

Hovering a name lights up the feature on the part, even behind other parts. Ticking it copies its edges into the sketch, linked as with Project; unticking takes them out again. A search field appears for more than 10 features (an assumed limit). A part without named features says so and suggests clicking its edges. A feature that is switched off, stands after the rollback bar, or is built from the sketch itself is not listed.

**Rationale.** UF-42 came from SRC-22 step 4, where the rail's V-slots and the nut's holes sit deep inside an assembly and are hard to click.

**Verification.** A rail, a beam and a nut are picked by name, and the projected positions are compared with the parts.

- TC-1 (Qt Test): Rail, beam and nut.
- TC-2 (GoogleTest): A part made here.
- TC-3 (GoogleTest): Untick.
- TC-4 (Qt Test): Hover, search and nothing to show.

---

### R-SKT-038 — The Sketches panel lists every sketch

**Requirement.** The Sketches tab, beside the model tree, shows a card for every sketch in the project: its picture, its name, the part it is in and how often it is used. Solids built from it, linked copies and references all count as uses. Sketches can be tagged, and the list can be narrowed by part, by tag and by used or not used, also combined.

Double-clicking a card opens the sketch. The picture is the sketch seen straight on, at the size of the history's step pictures (160 × 110 px), and is redrawn only when the sketch changes. An empty list says how to begin.

**Rationale.** UF-87. Members recognise a shape faster than the name "Sketch 7", so the picture comes first. The use count warns that a change will have consequences.

**Verification.** In a project of five sketches in two parts, the cards, the counts and each filter's result are read.

- TC-1 (Qt Test): Five sketches in two parts.
- TC-2 (Qt Test): Filters combine.
- TC-3 (GoogleTest): Pictures only when needed.
- TC-4 (Qt Test): Open, and an empty project.

---

### R-SKT-039 — Use a sketch again as an independent copy

**Requires:** R-SKT-038, R-SKT-005

**Requirement.** Choose Use here ▸ Copy on a sketch's card and place it like a library part: click a face, pick an anchor (its origin, a named point or a centre), and move it. It snaps to points, edges and centres. Rotate 90° (R) turns it anticlockwise, Mirror (M) flips it left to right, Enter accepts and Esc cancels. The placement can be changed later in the same way.

The copy has its own lines, rules and sizes. Changing one does not affect the other, and a note records where it came from. Sizes that use a parameter still use it. Lines that were projected in the source become ordinary lines, locked in place, because the copy sits somewhere else.

**Rationale.** SRC-28 gives the reason for placing by face and anchor: in other programs members struggle to move a copied sketch. How projected lines and parameters are treated is assumed; the sources do not say.

**Verification.** A copied sketch is placed turned and mirrored; its coordinates are compared, and then each side is edited.

- TC-1 (Qt Test): Turned and mirrored.
- TC-2 (GoogleTest): Independent.
- TC-3 (GoogleTest): Change the placement.
- TC-4 (GoogleTest): Parameters and projected lines.
- TC-5 (Qt Test): Cancel.

---

### R-SKT-040 — Add to this sketch, or show as reference: always asked

**Requires:** R-SKT-038

**Requirement.** When a sketch is brought into the one being edited, HackCAD always asks what is meant. This is so for the buttons on the card and for dragging the card onto the canvas.

- **Add to this sketch** copies the lines, with their rules and sizes. They become ordinary lines to edit.
- **Show as reference** shows them in violet dashes. They are there to line up with and never become part of the sketch.

Hovering a choice previews it in place. Neither is marked as the usual one. Esc, or a click elsewhere, adds nothing.

**As built.** The two choices stand under the list of cards, for the selected one, and in the chooser that a dropped card opens at the pointer. Both preview while hovered, and a choice that cannot be made is grey and says why. The sketch comes in where it lies in the project, seen square to the open sketch, and not at the drop point. Dropping a card while no sketch is open does nothing.

The copy is merged: its formulas are kept, edges that were projected from other parts become lines locked where they are, and references that the source itself shows are left out. A click beside the chooser closes it and does nothing else.

**Rationale.** UF-108 is a Must. A wrong guess in either direction is expensive: lines that turn up in the cut, or a copy that does not follow.

**Verification.** Each route leads to the question, and the document is unchanged until it is answered.

- TC-1 (Qt Test): Drop and choose.
- TC-2 (Qt Test): Leave without choosing.
- TC-3 (Qt Test): From the card.
- TC-4 (Qt Test): Shown already.

---

### R-SKT-041 — Reference overlays line up but never join in

**Requires:** R-SKT-040, R-SKT-026

**Requirement.** A reference shows another sketch's lines in violet dashes labelled REF. No other line uses that violet. New geometry snaps to it and can be constrained and dimensioned to it. When the other sketch changes, the reference changes and what was constrained to it follows.

A reference is never part of the sketch. It cannot be dragged by its points, closes no region and appears in no export. It comes in where the other sketch really lies, seen square to the open one, and can be moved, turned in 90° steps or mirrored.

Copy into sketch turns it, or just the selected lines, into ordinary lines. It can also be hidden, which changes nothing else, or removed, in which case the lines that depended on it stay where they are and are free again. A reference that would depend on itself is refused with the reason.

**As built.** The open sketch keeps a copy of the reference's geometry under IDs of its own, and every rebuild brings that copy in line with the source before the sketch is solved. That is why rules on it survive, and why a reference whose source is deleted keeps its lines: it is marked "source lost" and follows again if the source comes back.

- The reference turns and mirrors about the centre of its own outline. A move is a shift from where the source lies, so a moved reference still follows its source. It is brought in line too when the face under either of the two sketches moves.
- Where the two sketches are not parallel, a circle is seen as an ellipse, an arc as a spline through 17 points, and what is seen edge-on as a line.
- Move is done with the pointer. There are no number fields for it; a dimension from the reference to a shape places the shape, not the reference.
- Copy into sketch turns the lines into ordinary ones in place. They keep their IDs and rules and are locked where they are, until the lock is removed.
- A placed copy of a sketch leaves the source's references out.

**Rationale.** SRC-16's example is a display that must sit under the case's screen window. The board must follow the case, yet the window must not be cut into the board.

**Verification.** A board sketch is lined up with a case's opening; the case is changed, and the regions and the export are checked.

- TC-1 (GoogleTest): Centre a display under the window.
- TC-2 (GoogleTest): Never part of it.
- TC-3 (GoogleTest): Copy into sketch.
- TC-4 (GoogleTest): Hide, remove, move.
- TC-5 (GoogleTest): No loops.
- TC-6 (GoogleTest): The source is deleted.
- TC-7 (Qt Test): The list of references.
- TC-8 (GoogleTest): A plane moves below a reference.

---

### R-SKT-042 — Text in a sketch becomes outlines

**Requires:** R-SKT-011, R-SKT-022

**Requirement.** With the Text tool, click in the sketch, type a line of words, pick a font and set a height. The letters become closed outlines that can be engraved, raised or cut like any other region; the middle of an O is a hole. The height is that of a capital letter, and it can be a parameter. A text has one anchor point and can be dimensioned, aligned and turned as one piece.

The words stay editable. Double-click them, change STOP to HOLD, and whatever was made from them changes as well. The outlines are stored in the project, so it looks the same on a computer without that font; picking another font is then the way to change the words. At least one font comes with HackCAD and is the same everywhere. A character that the font lacks is drawn in the built-in font and pointed out.

That the height is measured on a capital letter, and the handling of missing fonts, are assumed. Equation curves are not part of this.

**As built (#80).** A text has a dashed construction line under it, from its anchor along the letters. Dimensions, rules and the angle go to that line, and deleting the text or the line deletes both. With Centre the anchor is the middle of the line of words. The font that comes with HackCAD is Inter Bold. The list of rules is hidden while the panel is open. The words are the name of the text in the sketch, such as Text · STOP. Copies that Mirror, Offset, a placed sketch or the library make have the line without the letters. Letters are set one after the other: pairs are not moved closer together, and scripts that join letters are not set correctly.

**Rationale.** SRC-23 labels a control panel with STOP, START, HOLD and HOME. If words were only outlines, every correction would mean starting again. Stored outlines keep shared projects the same on lab computers.

**Verification.** The outlines of STOP are counted and measured, edited, and reopened on a computer without the font.

- TC-1 (GoogleTest): STOP.
- TC-2 (GoogleTest): Place it like a shape.
- TC-3 (GoogleTest): Correct the words.
- TC-4 (GoogleTest): A computer without the font.
- TC-5 (Qt Test): The panel's limits.

---

### R-SKT-043 — Linked sketches follow their source

**Requires:** R-SKT-039

**Requirement.** Use here ▸ Linked places a sketch like a copy, but the lines stay those of the source. A chain chip names the source and leads to it. The instance itself cannot be edited, only moved, turned or mirrored, with Place again… in its menu.

Double-clicking it opens the source, under a banner such as "Changes affect 3 parts", which counts the parts that hold a linked instance. After Finish sketch, all of them rebuild. Unlink turns an instance into an ordinary copy in the same place, so nothing changes at that moment and it can then go its own way. If the source is broken, the instances keep their last good shape and say so.

**Rationale.** UF-89. Saying how many parts will change before the edit is what makes a link safe. SRC-28 made Linked the default for sketches from another part; the later documents let the member choose each time, and so does this.

**Verification.** One hole pattern is linked into three parts, changed, and unlinked in one of them.

- TC-1 (Qt Test): Three parts at once.
- TC-2 (Qt Test): Look, do not touch.
- TC-3 (GoogleTest): Unlink.
- TC-4 (GoogleTest): A broken source.

---

### R-SKT-044 — Links cannot loop, and shared sketches are not deleted by accident

**Requires:** R-SKT-043

**Requirement.** A linked sketch may not depend on the place where it is used. Sketches that would make such a loop are grey for Linked in the Sketches panel, and hovering one says why: "This would make a loop: Sketch 4 is built from Extrude 1 in Plate". An independent copy is still possible. Moving a step in the history so that a link would loop is refused in the same way.

Deleting a sketch that others link to asks first: "3 parts link to this sketch". Unlink all and delete turns each instance into an ordinary copy, so no part changes, and then removes the source. What the source's own part has built from the sketch goes with it, and the question names that too. One undo brings everything back. The question also comes when the sketch goes together with something else: with its part, or, for an interface sketch, with its joint or one of the two parts of it in the assembly. Then it says, for example, "3 parts link to a sketch that is deleted with Plate", and names the sketch.

**Rationale.** Guard rails from SRC-28. A loop has no right answer, so it is better greyed out beforehand than reported afterwards.

**Verification.** Direct and indirect loops are tried and refused, and a shared sketch is deleted without changing the parts that used it.

- TC-1 (Qt Test): Direct and through a chain.
- TC-2 (GoogleTest): Reordering.
- TC-3 (Qt Test): Delete a shared sketch.

---

### R-SKT-045 — One interface sketch shapes both sides of a join

**Requires:** R-SKT-011

**Requirement.** For a join between two parts (a dovetail, a peg and socket, a lid's lip), select the joint and choose Interface sketch. The sketch lies on the plane where the parts meet and belongs to the joint. Draw the shape once and say which part adds it; the other has it cut. The two can be swapped.

The cut is larger than the shape by the fit clearance on every side, and deeper by the same amount (the extra depth is assumed). The fit is picked as Clearance, Running, Slip or Press, with the number from the printer or machine profile, or typed in the field Per side. Change the shape, the depth or the fit, and both parts follow. Each part's history shows the join as a step of its own.

If one side cannot be built, for example because the cut would break through, the preview is red with the reason and nothing is applied.

**Rationale.** UF-90 is a Must. The parts match because there is only one shape; two sketches with equal numbers would drift apart at the first change. Fits use the same profile values as every other fit.

**Verification.** A dovetail is drawn once; both parts' volumes and the gap between them are measured, before and after a change.

- TC-1 (GoogleTest): A dovetail with 0.2 mm.
- TC-2 (GoogleTest): One change, two parts.
- TC-3 (Qt Test): The named fits.
- TC-4 (GoogleTest): In the history, and with the joint.
- TC-5 (Qt Test): It does not fit.

---

### R-SKT-046 — Marks and size labels give way where the sketch is too small to read

**Requires:** R-SKT-018, R-SKT-032

**Requirement.** When a sketch is zoomed out, its marks give way rather than pile up. A rule's glyph is left out while the shortest curve it ties is under 36 px on screen (a circle counts by its diameter), and a dimension while what it measures is under 24 px. They come back at 40 px and 28 px, a little later than they went, so a mark at the edge does not flicker while zooming. No glyph is drawn over another glyph or a label; one that finds no free place near its geometry is left out. The marks of a conflict, and those of the shapes the member selects or points at, always stay. The hint bar says how many marks are left out.

Leaving a mark out is only drawing: the rules, the marks hidden in the rule list and the member's filter stay as they are. The filter of R-SKT-018 comes first, and only what it shows is thinned out and counted.

**Rationale.** The developer saw the marks of a zoomed-out sketch overlap into a heap (SRC-37). A mark beside a curve shorter than two marks cannot say which curve it belongs to, and a label longer than what it measures cannot be read beside it; those are the thresholds. Selecting a shape is the way to see its marks without zooming.

**Verification.** A sketch of 40 rules is zoomed out from where every mark is drawn until it is about 150 px across and in again; at each step the drawn marks are counted and checked for overlaps, and the rules are compared with those before.

- TC-1 (Qt Test): Glyphs of short curves give way.
- TC-2 (Qt Test): Short dimensions give way.
- TC-3 (Qt Test): No glyph over another.
- TC-4 (Qt Test): Conflicts and the selection keep their marks.
- TC-5 (Qt Test): The count, and nothing changes in the sketch.
- TC-6 (Qt Test): The count shortens first, then the filter's words.

---

### R-SKT-047 — A selected sketch is drawn in place in the 3D view

**Requires:** R-SKT-005, R-SKT-006, R-VIEW-003

**Requirement.** A finished sketch can be selected in the model tree or the Sketches tab, and the 3D view then draws it where it lies: its plane as a light rectangle around its shapes, its shapes in the accent colour with their regions lightly filled, red, green and blue arrows for its X and Y axes and its normal, and a label with its name and what it lies on. The blue arrow points to the side a positive extrude goes. Where a body is in front, those lines are dashed, so a sketch inside or behind the model can still be followed. The camera does not move. A sketch that lost its face is shown where it last was, and says so.

**Rationale.** A sketch has no body, so before this nothing in the view showed where one was, and the member could not tell where an extrude from it would start (SRC-37). The arrows answer "which way is up and which way will it grow"; keeping the camera still keeps the member's own view of the model.

**Notes for the builder.** The selection holds items of bodies only; a sketch has to become an item of the selection, so the tree, the Sketches tab and the view agree (R-VIEW-003 C7).

**As built (#229).** A sketch in the selection is an item of kind body with the sketch's ID, as the model tree made it already; the view keeps it through a rebuild. The drawing is a layer of the view (`SketchInPlace`), not part of the scene: the plane, the fills, the curves and the three arrows are drawn depth-tested, and the same lines again in dashes at half strength over everything, so where nothing hides them the dashes lie on the solid lines. Each sketch takes 11 of the renderer's 24 layers, so at most two selected sketches are drawn at a time. The face in the label is named in the core's words (`naming::words`), such as "Side 1" or "Top face"; the model tree does not name faces. Sketches still cannot be picked in the view; a click on one fell through to the empty space behind and deselected it, reported as a bug in SRC-38 (#240).

**Picking the drawn sketch (#240).** The drawing answers the pointer like the things of the model: a click on its curves, its filled regions or its label keeps the sketch selected, Shift+click takes it out, a double-click opens it, and hovering draws its curves thicker in the hover colour. The bare plane rectangle takes the pointer only where nothing of a body is under it (a face, or an edge or vertex within 6 px, as the view would pick it), and a body face in front of the sketch is found first, so the model can still be picked around and in front of a selected sketch. Only a click where nothing is, neither a body nor the drawing, is a click on empty space (C8).

**The label in the window (#250).** The renderer draws the label's box and text last, over everything. The view also keeps a label widget at the same place for screen readers; where the renderer draws into the window itself (macOS, Windows, Linux with X11), Qt painted that widget's place as an empty white box over the picture, and as the widget follows the camera a moment late, part of the text showed beside the box while the view turned. The widget now has a window of its own that stays unseen, as the view corner has, and the bottom view's labels likewise.

**A stray click keeps it (#257, SRC-40).** A click on empty space, or on anything that is not a part, used to deselect the sketch and hide it, which the developer found confusing and expected to happen often. A selected sketch now stays until something else is picked, it is Shift-clicked, Esc is pressed or the lists choose otherwise. With no sketch selected, a click on empty space still clears the selection (R-VIEW-003 C4). A box drag follows the same rule (#251): one that encloses or, from right to left, crosses no part of a body keeps the sketch, wherever it lies, within the sketch's drawing or beside it; one that holds parts selects them, as any other pick does, and so does a box from right to left over the label that crosses a face behind it.

**Leaving a sketch (#256).** Finishing a sketch used to leave nothing selected, and the Sketches tab, listed again to drop the "(open)" mark, could select whichever card was current, so the first sketch showed up selected instead of the one just edited. Leaving a sketch by Finish sketch, Esc or another workspace now selects that sketch, so the member sees at once where it lies (C13); a sketch left empty is removed as before. Listing the sketches only remembers the current card and never selects it.

**Verification.** A sketch on the side face of a box is selected from the model tree and from the Sketches tab; the drawn rectangle, curves, arrows and label are read from the view, the camera is compared before and after, and the normal arrow is compared with the direction of an extrude of the sketch.

- TC-1 (Qt Test): Select a sketch from the tree and the Sketches tab.
- TC-2 (Qt Test): The plane around the shapes.
- TC-3 (Qt Test): Shapes and arrows.
- TC-4 (Qt Test): What a body hides is dashed.
- TC-5 (Qt Test): The label, also for a lost face.
- TC-6 (Qt Test): A click on the drawn sketch keeps it selected.
- TC-7 (Qt Test): The label can be read over the planes, from every side.
- TC-8 (Qt Test): A click where no part is keeps a selected sketch.
- TC-9 (Qt Test): A box that holds no part keeps a selected sketch.
- TC-10 (Qt Test): The sketch just left stays selected.

---

### R-SKT-048 — Bodies can be hidden while a sketch is open

**Requires:** R-SKT-015

**Requirement.** While a sketch is open, a small button at the right end of the hint bar (24 × 24 px at 100 %) hides the solid model and shows it again. With the bodies hidden only the sketch is on screen: its grid, its projected edges and its marks. Nothing else changes: the camera, the tool and the selection stay, and the model is still rebuilt after every change, so it is current when it comes back. Project and From part need the bodies to pick from, so they show them while they are on; so do Pick a new source and picking a new face for a lost face. The choice is the member's, like the mark filter: it holds for every sketch and project, starts with the bodies shown, and never goes into the project file. Outside a sketch the bodies are always shown.

**Rationale.** Editing a sketch with the model updating live is useful, but the solid can be in the way of the drawing (SRC-37). The button sits with the other sketch display switches in the hint bar; the row under the view cube holds the view controls that work everywhere (R-VIEW-015). It has no key, as in a sketch plain letters start tools (UXR-SKETCH-002).

**Verification.** A sketch on a body is opened with the bodies shown and hidden; the bodies in the view, the camera, the tool, the rebuilt model and the member's setting are read after each click and after reopening.

- TC-1 (Qt Test): The button and its words.
- TC-2 (Qt Test): Only the sketch stays.
- TC-3 (Qt Test): The model follows while hidden.
- TC-4 (Qt Test): Project shows the bodies.
- TC-5 (Qt Test): The choice is the member's.

---

### R-SKT-049 — The Dimension tool never places a size twice

**Requires:** R-SKT-028, R-SKT-031

**Requirement.** The Dimension tool never puts a second size on a shape (SRC-38). When the picked items already carry the size the mouse points at, the tool lights that size instead of a ghost and a click opens it for a new value. When the other sizes and rules already decide the value, the ghost is shown before the click as a reference in grey brackets, and the click places it as a reference, which only measures. Either way nothing is added that could clash, so the conflict card does not open for a size the tool places.

**Rationale.** The developer found that a shape that was already dimensioned took a second size, which then clashed. The conflict card explains a clash after the fact; it is better that the tool does not make one. A reference is still useful, to read a size that follows from the others (F-SKT-8.AC4), so the redundant case places one rather than refusing.

**What stays with the conflict card.** A typed value the shape cannot take (a triangle side longer than the other two together), a rule added to geometry that sizes already fix, Make driving on a reference (R-SKT-031 C6), and a parameter whose new value clashes. These are clashes no pick can foresee.

**Notes for the builder.** C3 asks the solver about a candidate constraint without adding it: the redundancy test that already turns a placed size into a reference (R-SKT-031 C8) can run on a copy, or on the Jacobian rank with and without the candidate. "The same kind" compares the constraint type and the entities, in either order. C4 is checked when the kind or the items change, not on every mouse move.

**As built (#239).** The first click on a shape picks it as before; the state of C1 or C5 shows while the mouse chooses the kind, and the click that would place the size does what C2 or C6 says. A radius and a diameter of the same circle count as one kind, so a circle with a radius is not given a diameter beside it; a size that is there as a reference counts too, and its click says that it is measured. C3 counts the sketch's degrees of freedom with and without the candidate (the rank of the solver's equations, `sketch::freedoms`): a candidate that takes none away is already decided. On a sketch of 200 entities the answer takes about 25 ms in an optimised build.

**Verification.** For a line with a length, a rectangle with its width on the top edge, a circle with a diameter and two lines with an angle, each second pick is read for its ghost, hint and what the click adds; the conflict card never opens.

- TC-1 (Qt Test): A size that is there is offered to change.
- TC-2 (Qt Test): A size the others decide is placed as a reference.
- TC-3 (Catch2): The solver tells a determined value without changing the sketch.
- TC-4 (Qt Test): The conflict card stays for typed values.

---

### R-SKT-050 — A hovered rule stands out from the rest of the sketch

**Requires:** R-SKT-017, R-SKT-018

**Requirement.** Pointing at a rule, in the Constraints list or at its glyph, makes the geometry it ties together stand out: its curves are drawn thick in the hover colour on a soft halo, its points become dots, and everything else in the sketch steps back to a third of its strength. The rule's glyph and its row light together. It shows at once and goes when the pointer leaves.

**Rationale.** The developer found the highlight too subtle to notice (SRC-38). It was the same line redrawn 3.5 px wide in a light blue, over free geometry that is itself blue and 2 px wide, so it differed by little more than a shade. Width, a halo, dots and the dimming of the rest make it a difference of shape and brightness, which also reads without colour (UXR-SHELL-002 C2).

**Notes for the builder.** The geometry that a rule ties is found as for R-SKT-017 C4 (`SketchMarks::draw`, the lit layer). The dimming is the opacity of the other layers of the sketch canvas and the marks, not a veil over the view, so the bodies behind a sketch are not dimmed. Conflicting rules stay at full strength (R-SKT-018 C7).

**Verification.** The layers of a sketch with a hovered rule are read for widths, colours and opacities in each theme; a greyscale screenshot shows the tied geometry apart from the rest.

- TC-1 (Qt Test): Hovering a row makes its geometry stand out.
- TC-2 (Qt Test): Hovering a glyph does the same, and the row lights.
- TC-3 (Qt Test): Every theme, and without colour.

---

### R-SKT-051 — Sketch on an origin plane without selecting one first

**Requires:** R-SKT-005, R-SKT-015

**Requirement.** A sketch can always be put on one of the three origin planes, the Top (XY), Front (XZ) and Right (YZ) planes, without selecting anything first (SRC-38). The Sketch tool starts whatever is selected and drops a selection it cannot use. While it waits for a face or plane, the hint bar has a small button for each origin plane: hovering one lights the plane, a click starts the sketch on it. The planes are drawn large enough to reach around the model, so they can also be clicked beside it.

**Rationale.** The developer could not put a sketch on a base plane. Sketch with nothing selected did wait for a click on a plane (SCR-SKETCH-01 I9), but the planes were drawn 100 mm across and a face is taken before a plane, so in a woodworking project the boards covered them; and with a body or a step selected, as after an extrude, the Sketch tool was greyed with "Select a face first". Buttons that name the planes reach them wherever they are, and give newcomers the words XY, XZ and YZ that other CAD programs use.

**Notes for the builder.** The Sketch tool's usable selections are in `tool_words.cpp` (`NOTHING | FACE`); C1 makes it usable with any selection, and `SketchPlacement::begin()` already takes one face. The hint bar buttons belong to `SketchPlacement` beside its hint; their hover uses the same lit plane as `targetAt()`. C5 changes `PLANE`, the half side of 50 mm, into a size from the bodies' bounding box, in the view's origin planes and in `targetAt()` alike.

**Verification.** With a body selected in a project whose boards cover the origin, Sketch starts, offers the three planes in the hint bar, lights each on hover and starts a sketch on the one clicked.

- TC-1 (Qt Test): Sketch starts with a body selected.
- TC-2 (Qt Test): The plane buttons.
- TC-3 (Qt Test): The planes reach around the model.

---

### R-SKT-052 — A polygon keeps its number of sides and width

**Requires:** R-SKT-009, R-SKT-017, R-APP-029

**Requirement.** A polygon remembers that it is one. Selecting it in an open sketch shows its number of sides and width in the panel, and changing the count redraws it in place as one undo step; rules on sides that are gone go with them, and the panel says how many.

**Rationale.** Testers found the number of sides hard to set while drawing and could not change it afterwards without drawing again (SRC-41). Until now the core made a polygon from a construction circle, lines and rules, and kept no count (Draft::polygon), so C1 adds a record of it. C9 lets polygons in existing projects be found from their shape.

**As built (#265).** The polygon's record is kept in the sketch beside its lines (`polygons`: construction circle and count); a recognised polygon from before C1 gets one on its first change. Width is the diameter rule on the construction circle when there is one, and otherwise the circle as drawn. A polygon whose corners are rounded or chamfered keeps its count until its corners are set to Sharp in the Corners panel, which the refusal says. TC-2 has a length on its seventh side, not a second horizontal rule: sides 1 and 7 of an octagon are perpendicular, so two horizontal rules would fight.

**Verification.** Qt Test on an open sketch, reading the entities and rules of the core.

---

### R-SKT-053 — The value fields show that they take typing

**Requires:** R-SKT-008, R-SKT-009

**Requirement.** The fields beside the pointer look like fields and a line under them says how to use them, until the member has used them on three shapes. A polygon's number of sides steps with Up and Down or small − and + buttons, so no typing is needed.

**Rationale.** Testers did not see that the fields took typing (SRC-41). Like the other newcomer aids the line is on at first and goes away by itself once the member has shown they know; Reset hints brings it back.

**Verification.** Qt Test with the Polygon and Rectangle tools, reading the fields and the profile.

---

### R-SKT-054 — Axes stay visible while a sketch is open

**Requires:** R-SKT-015

**Requirement.** While a sketch is open the axes stay in the view. The sketch's own x and y run through its origin across the whole view; where the X, Y or Z line of the project's origin lies in the sketch's plane it is drawn too, in its own colour: X red, Y green, Z blue. On the Top plane the sketch's axes are the X and Y lines, on the Front plane X and Z, on the Right plane Y and Z. A line that crosses the plane is only the origin mark. The grey reference planes, the rectangle of a selected sketch and the ground grid stay out of an open sketch, also in a project without bodies. Only while the member picks a new place for the open sketch do the planes come back, because they can be clicked.

**Rationale.** An earlier request hid the grey reference planes while sketching (SRC-43); the axes went with them, because only the ground grid of R-VIEW-016, which is for the 3D view without a sketch, drew the X and Y lines, and the sketch drew nothing but a small cross. The axes are what tells a maker where zero is, so they stay.

**Verification.** The layers of the view are read on each plane and on a face, with the bodies shown and hidden.

- TC-1 (Qt Test): The Top, Front and Right planes.
- TC-2 (Qt Test): A sketch on a face.
- TC-3 (Qt Test): No plane, bodies shown and hidden, 200 %.

---

### R-SKT-055 — Rulers along the edges of the sketch view

**Requires:** R-SKT-015, R-SKT-054

**Requirement.** Along the bottom and left edges of an open sketch, small labels give the coordinate of the grid lines in the sketch's own axes, in the project's units, counted from the sketch's origin. They follow zoom and pan. They are spread so that they never touch: at most one label to 48 px of line, and wide labels such as 1 31/32 in are given more room. The line through the origin is always labelled, so zero is always found.

**Rationale.** A grid says how far apart things are but not what the lines are worth (SRC-43). The labels let a maker read a size or a place without dimensioning it, and are kept small and plain so that they do not take the view from the drawing.

**Verification.** The labels are read at many zooms, units, planes and looks.

- TC-1 (Qt Test): Values and units on each plane.
- TC-2 (Qt Test): Spacing at every zoom.
- TC-3 (Qt Test): The looks, the scale and picking.

---

### R-SKT-056 — A sketch has an origin that the member can set

**Requires:** R-SKT-005, R-SKT-055

**Requirement.** Every sketch has an origin. It starts as the 0,0 of the plane: the project's origin for a sketch on Top, Front or Right, the centroid of the face for a sketch on a face. A member can set a local origin by right-clicking a point, the mark or an empty place, or by typing its x and y; the rulers, the dimensions to the origin and the origin mark then count from it. Reset origin goes back to the plane's own 0,0. The origin is kept with the sketch through rebuilds, saving and opening.

**Setting the origin moves nothing.** No shape moves, no rule or dimension changes its value, and the sketch stays where it lies in the model: a local origin is a reference inside the sketch, not an attachment. Rules made earlier, such as Lock position, keep the point they were made to; a rule made afterwards to the origin counts from the new one. Extrude, the Sketch x and Sketch y axes of Revolve and the arrows of a selected sketch keep the plane's own 0,0.

**Rationale.** Plans are measured from a corner or a centre, not from where the plane puts zero, and every measurement from one common point is easier to read and to check (SRC-43).

**Verification.** See V1.

- TC-1 (Qt Test): The default origin.
- TC-2 (Qt Test): Setting and resetting by each route.
- TC-3 (Qt Test): Nothing moves, rules keep their point.
- TC-4 (Qt Test): Rebuild, save, open and undo.
- TC-5 (Qt Test): Measuring from the origin.

---

### R-SKT-057 — Only the sketch can be picked while it is open

**Requires:** R-SKT-015, R-SKT-026, R-SKT-047

**Requirement.** While a sketch is open, the model behind it cannot be picked: its faces, edges and bodies do not light up and are not selected, and a click on them is a click on the empty canvas. The tools that take edges or faces of the model as references are the exception, for as long as they are on; so is Measure, which reads the model and selects nothing. The face the sketch lies on is tinted in the colour that planes have.

**Rationale.** With no tool on, a click beside the sketch's shapes went through to the model and selected the face behind it, although no sketch command works on a face; what happened next was undefined (SRC-44). The tint uses the plane colour at the strength it has for a selected sketch's plane, because no shape, region, reference or conflict of a sketch uses that colour.

**Verification.** Clicks, hover and layers are read from the view.

- TC-1 (Qt Test): Clicks on the model select nothing.
- TC-2 (Qt Test): The reference tools still pick.
- TC-3 (Qt Test): The tint of the sketch's face.

---

### R-SKT-058 — A polygon can be turned after it is drawn

**Requires:** R-SKT-052

**Requirement.** A selected polygon shows its angle beside its number of sides and its width. Typing another one turns it about its centre, and the angle then holds like any size. A button turns it by half a corner, from a corner on top to a flat side on top. Where another rule already sets the direction, the field is grey and says which rule it is.

**Rationale.** The direction of a polygon was set by the second click that drew it, and testers found no way to change it afterwards (SRC-44). For a nut pocket the direction matters: it decides whether the nut goes in with a flat side or with a corner first.

**Verification.** The corners are read after each change.

- TC-1 (Qt Test): A hexagon is turned by typing and by the button.
- TC-2 (Qt Test): A direction held by another rule.
- TC-3 (GoogleTest): A held angle stays through other changes.
- TC-4 (Qt Test): Enter holds the angle that is shown.

## Revision history

| Version | Date | Change |
|---|---|---|
| 0.21.4 | 2026-12-30 | as built (#166): the count and place limits of a sketch pattern, how its copies behave and which are refused, and how a pattern is stored in the sketch; audit (#402): the limit of 10 000 copied lines and curves as built; as built (#80): text in a sketch as outlines |
| 0.21.1 | 2026-12-25 | The list of references names each source, Library part for a part shape (#354); Source: the criterion for a held direction (#354) |
| 0.21.0 | 2026-12-25 | as built (#62): the References section, dragging a card onto the canvas, refused and lost references; C2 names the field Angle of R-SKT-058 (#338); New R-SKT-057: Only the sketch can be picked while it is open |
| 0.20.12 | 2026-12-21 | as built (#61): cards are list rows without hover enlarging or dragging; Use here sits under the list, Linked grey until linked copies are built; the placement handles are an Anchor list, Rotate 90°, Mirror and OK in the hint row, A takes the next anchor; Tags… gives tags; no search box entry; mockup and canvas as built |
| 0.20.4 | 2026-12-21 | as built (#300): the origin dialog is a small window that closes on a click elsewhere, a formula is worked out once, the letter O stands at the lower right of the mark, Dimension takes the mark as a point, and rules keep the origin of their making in from |
| 0.20.3 | 2026-12-21 | as built (#299): rulers only while the view looks straight at the plane, plates behind the texts, names in the text colour, no unit, and what gives way at the ends of an edge |
| 0.20.2 | 2026-12-21 | as built (#298): the origin planes come back while a new place is asked for the open sketch, because they are what can be clicked (C4, TC-3) |
| 0.19.7 | 2026-12-19 | as built (#277): a step after the sketch that fails neither moves the sketch to the origin nor marks it face lost, when the face is found, settled or the project opened |
| 0.19.6 | 2026-12-19 | as built (#276): the sketch plane is found on its face as the body stood before the sketch, in the place shown and in every feature built from it; a later feature on that face moves neither |
| 0.19.3 | 2026-12-19 | as built (#265): TC-2 has a length on the seventh side, as two horizontal rules on sides 1 and 7 of an octagon fight; the prose says where the record is kept, what Width reads, and that rounded corners block a new count |
| 0.18.0 | 2026-12-19 | SRC-41 (#269): rename in place and in Properties (R-APP-028, R-APP-029, R-SKT-038 C6 TC-2); polygon keeps sides and width (R-SKT-052); fields that say they take typing (R-SKT-053); drag orbits, Option+drag pans, sideways two-finger drag and wheel pan, hint (R-VIEW-002 C3 C10 C12 C13 C16-C18, TC-2 TC-5 TC-6 TC-8 TC-9); Shift+drag box, provisional (R-VIEW-003 C6 TC-3, R-SKT-047 C8 TC-9); SRC-41 (#269): keep TC-2 (filters), the rename test is TC-5; TC-4 opens with Enter; New R-SKT-053: The value fields show that they take typing |
| 0.17.2 | 2026-12-19 | audit (#258): as built — preview built in A-EVAL-1, A-API-1 (P21), A-REND-1; test cases backfilled for R-HIST-004 C12 and R-SKT-037 C1; release attribution of R-TYPE-015 CR-2 and R-HIST-014 CR-1 (released in 0.14.11 with #250) |
| 0.17.1 | 2026-12-19 | as built (#39): benchmarks compared with the version before on one runner, in two runs, budgets scaled to the runner |
| 0.17.0 | 2026-12-18 | as built (#256): leaving a sketch by Finish sketch, Esc or another workspace selects that sketch alone, marked in both lists and drawn in place; listing the sketches again does not change the selection (C13); TC-10 |
| 0.15.1 | 2026-12-18 | as built (#251): a box drag that encloses or crosses no part of a body keeps a selected sketch, within its drawing or beside it; a box that holds parts selects them (C8); TC-9 |
| 0.15.0 | 2026-12-18 | SRC-40 (#257): a click where no part is keeps a selected sketch selected and drawn (C8, V1); TC-1 and TC-6 follow; TC-8 |
| 0.14.11 | 2026-12-18 | as built (#250): the label is drawn over everything and can be read from every side (C6); its screen-reader widget has an unseen window where the renderer draws into the window, so Qt no longer paints an empty box over it; TC-7 |
| 0.14.7 | 2026-12-18 | as built (#239): a radius and a diameter of one circle are one kind and a reference that is there counts too, its click saying it is measured; the two-item hint; R-SKT-023 TC-3 adds the clashing width as a rule, since the Dimension tool places a width the halves decide as a reference |
| 0.14.1 | 2026-12-18 | as built (#240): the bare rectangle yields to anything of a body the view would pick, a face or an edge or vertex within 6 px (C10); TC-6 clicks Sketch 3's rectangle beside and behind the box, as Sketch 2's lies wholly on its face |
| 0.13.0 | 2026-12-18 | SRC-38 (#240): a click on the drawn sketch keeps it selected (C10-C12, C8 empty space), TC-6; New R-SKT-050: A hovered rule stands out from the rest of the sketch; New R-SKT-051: Sketch on an origin plane without selecting one first |
| 0.12.7 | 2026-12-18 | as built (#232): audit: A-BLD-1 P7 K6 the kernel's inline functions are hidden (#30); R-SKT-046 C9 TC-6 the count and the filter's words shorten (#228) |
| 0.12.6 | 2026-12-18 | as built (#220): a clash that names its rules and finds no way out tries each rule alone again with the patient solver; 3/24 offers two ways and wishes::NO_WAY is empty |
| 0.12.3 | 2026-12-18 | as built (#228): a closed curve counts by its widest extent on screen, a taken-over shape's mark by that shape, a rule that ties no curve does not give way by C1; TC-3, TC-5 and V1 start where every mark is drawn (5 px/mm for the test sketch) and TC-5 checks the count of one |
| 0.12.2 | 2026-12-18 | as built (#229): Shift+click adds or takes out a sketch in either list, marked in both; at most two selected sketches are drawn (11 of the view's 24 layers each); the label is centred under the lowest corner and names the face in the core's words, such as Side 1 |
| 0.12.1 | 2026-12-17 | as built (#230): C6, S10 and the TC Givens as built — Pick a new source and picking a new face for a lost face also show the bodies; Sketch 1 is a rectangle on the Top plane that the extrude uses, the projecting tests use Sketch 2 drawn after it; E13 off has no frame or fill under the pointer |
| 0.10.37 | 2026-12-17 | as built (#37): TC-1 uses parts made in the project with named cuts (no library parts yet, C1 not verified); C8 for what is not listed, verified by TC-2 |
| 0.10.36 | 2026-12-17 | as built (#26): a group is one radius dimension and equal rules, a chamfer measured on a construction arc; one rule row per group, also for a chamfer; badges only while the shape is selected and no tool is on; colours after A and B; the refusal is said under the field; Own value offered beside Make equal; the panel above the rules |
| 0.10.34 | 2026-12-17 | as built (#25): the Guided · Standard switch in the hint bar under the view, following guided mode until chosen; the lines in the colour of defined sketch lines at 70 %; labels beside upright lines 4 px clear; the tests in Qt Test on the sketches they build |
| 0.10.29 | 2026-12-17 | as built (#191): TC-5 multiplies the limits by how many times slower the computer runs (timing::slower()), counts every card in the mean, holds the known slow cards to 3 s and does not judge times in the simulator |
| 0.10.28 | 2026-12-17 | as built (#221): audit of the clean-ups #179-#189, #177, #191, #217 and the known gaps #218-#220 |
| 0.10.27 | 2026-12-17 | as built (#191): the clash time, every way out and the note of a measured size are tested by clash_wishes.cards_in_time, every_way_out_holds and all_440 (with HACKCAD_LONG_TESTS=1) and ViewportDimensionTest::aMeasuredHeightFollows; the known slow clashes and 3/24 without a way out are listed by name |
| 0.10.26 | 2026-12-17 | as built (#177): the conflict card opens with the first way out and the other ways are looked for beside the window (R-SKT-023 C8 and TC-7, DLG-SKETCH-03 E7 and S3, A-API-1 P19 views read apart, A-UI-1 the card as LatestJob's second user) |
| 0.10.15 | 2026-12-16 | as built (#178): audit of the specification against the code at cdc21fa8; clauses, tests and prose of the card, naming, rebuild, dimension, files and shell as built |
| 0.10.13 | 2026-12-16 | as built (#24): the Dimension tool is usable; the menu, the keys, Esc, the units of labels and three decimal places in inches as the app shows them |
| 0.10.9 | 2026-12-16 | as built (#20): projected edges, their links and what happens when a source is lost |
| 0.10.8 | 2026-12-16 | as built (#19): the conflict card; several rules go together where no single one settles a clash, the other ways are in a menu of their own button, and the wording of the sentences and notes |
| 0.10.4 | 2026-12-15 | as built (#17): Constrain works, the filter keeps the marks of a conflict, the hint bar names the rules that fight, and the words of the list and the picker |
| 0.10.1 | 2026-12-15 | audit (#168): items brought in line with what is built; R-VIEW-015 gains C11 (size of the row, F-VIEW-1.AC13) and TC-3, R-SKT-012 TC-8 for C8 |
| 0.9.3 | 2026-12-15 | as built (#16): closing and adding tangents to splines, sizes that go to the corner of a fillet, what a trim leaves, IDs never used again, one undo step for each change, points on the mirror line, and how the five tools are used |
| 0.8.12 | 2026-12-15 | as built (#15): what moving the view, keys, undo, drags and closing do in the middle of a shape; the origin and existing points as snaps; regions found by the sketch solver |
| 0.8.11 | 2026-12-15 | as built (#14): what the sketch is attached to, how a lost face returns or never is replaced, faces without a name are refused, and S with nothing selected lets the next click pick |
| 0.8.6 | 2026-12-15 | as built (#161): TC-1 does not judge times in the simulator |
| 0.8.4 | 2026-12-15 | as built (#160): TC says how the time is measured, in batches, the best judged |
| 0.8.0 | 2026-12-15 | as built (#13): the benchmark comparison is a Python build test, build.benchmarks; the timing test is skipped in sanitizer and unoptimised builds |
| 0.2.0 | 2026-12-14 | Page created |
| 0.21.1 | 2026-12-25 | The list of references names each source, Library part for a part shape (#354); Source: the criterion for a held direction (#354) |
| 0.21.0 | 2026-12-25 | as built (#62): the References section, dragging a card onto the canvas, refused and lost references; C2 names the field Angle of R-SKT-058 (#338); New R-SKT-057: Only the sketch can be picked while it is open |
| 0.20.12 | 2026-12-21 | as built (#61): cards are list rows without hover enlarging or dragging; Use here sits under the list, Linked grey until linked copies are built; the placement handles are an Anchor list, Rotate 90°, Mirror and OK in the hint row, A takes the next anchor; Tags… gives tags; no search box entry; mockup and canvas as built |
| 0.20.4 | 2026-12-21 | as built (#300): the origin dialog is a small window that closes on a click elsewhere, a formula is worked out once, the letter O stands at the lower right of the mark, Dimension takes the mark as a point, and rules keep the origin of their making in from |
| 0.20.3 | 2026-12-21 | as built (#299): rulers only while the view looks straight at the plane, plates behind the texts, names in the text colour, no unit, and what gives way at the ends of an edge |
| 0.20.2 | 2026-12-21 | as built (#298): the origin planes come back while a new place is asked for the open sketch, because they are what can be clicked (C4, TC-3) |
| 0.19.7 | 2026-12-19 | as built (#277): a step after the sketch that fails neither moves the sketch to the origin nor marks it face lost, when the face is found, settled or the project opened |
| 0.19.6 | 2026-12-19 | as built (#276): the sketch plane is found on its face as the body stood before the sketch, in the place shown and in every feature built from it; a later feature on that face moves neither |
| 0.19.3 | 2026-12-19 | as built (#265): TC-2 has a length on the seventh side, as two horizontal rules on sides 1 and 7 of an octagon fight; the prose says where the record is kept, what Width reads, and that rounded corners block a new count |
| 0.18.0 | 2026-12-19 | SRC-41 (#269): rename in place and in Properties (R-APP-028, R-APP-029, R-SKT-038 C6 TC-2); polygon keeps sides and width (R-SKT-052); fields that say they take typing (R-SKT-053); drag orbits, Option+drag pans, sideways two-finger drag and wheel pan, hint (R-VIEW-002 C3 C10 C12 C13 C16-C18, TC-2 TC-5 TC-6 TC-8 TC-9); Shift+drag box, provisional (R-VIEW-003 C6 TC-3, R-SKT-047 C8 TC-9); SRC-41 (#269): keep TC-2 (filters), the rename test is TC-5; TC-4 opens with Enter; New R-SKT-053: The value fields show that they take typing |
| 0.17.2 | 2026-12-19 | audit (#258): as built — preview built in A-EVAL-1, A-API-1 (P21), A-REND-1; test cases backfilled for R-HIST-004 C12 and R-SKT-037 C1; release attribution of R-TYPE-015 CR-2 and R-HIST-014 CR-1 (released in 0.14.11 with #250) |
| 0.17.1 | 2026-12-19 | as built (#39): benchmarks compared with the version before on one runner, in two runs, budgets scaled to the runner |
| 0.17.0 | 2026-12-18 | as built (#256): leaving a sketch by Finish sketch, Esc or another workspace selects that sketch alone, marked in both lists and drawn in place; listing the sketches again does not change the selection (C13); TC-10 |
| 0.15.1 | 2026-12-18 | as built (#251): a box drag that encloses or crosses no part of a body keeps a selected sketch, within its drawing or beside it; a box that holds parts selects them (C8); TC-9 |
| 0.15.0 | 2026-12-18 | SRC-40 (#257): a click where no part is keeps a selected sketch selected and drawn (C8, V1); TC-1 and TC-6 follow; TC-8 |
| 0.14.11 | 2026-12-18 | as built (#250): the label is drawn over everything and can be read from every side (C6); its screen-reader widget has an unseen window where the renderer draws into the window, so Qt no longer paints an empty box over it; TC-7 |
| 0.14.7 | 2026-12-18 | as built (#239): a radius and a diameter of one circle are one kind and a reference that is there counts too, its click saying it is measured; the two-item hint; R-SKT-023 TC-3 adds the clashing width as a rule, since the Dimension tool places a width the halves decide as a reference |
| 0.14.1 | 2026-12-18 | as built (#240): the bare rectangle yields to anything of a body the view would pick, a face or an edge or vertex within 6 px (C10); TC-6 clicks Sketch 3's rectangle beside and behind the box, as Sketch 2's lies wholly on its face |
| 0.13.0 | 2026-12-18 | SRC-38 (#240): a click on the drawn sketch keeps it selected (C10-C12, C8 empty space), TC-6; New R-SKT-050: A hovered rule stands out from the rest of the sketch; New R-SKT-051: Sketch on an origin plane without selecting one first |
| 0.12.7 | 2026-12-18 | as built (#232): audit: A-BLD-1 P7 K6 the kernel's inline functions are hidden (#30); R-SKT-046 C9 TC-6 the count and the filter's words shorten (#228) |
| 0.12.6 | 2026-12-18 | as built (#220): a clash that names its rules and finds no way out tries each rule alone again with the patient solver; 3/24 offers two ways and wishes::NO_WAY is empty |
| 0.12.3 | 2026-12-18 | as built (#228): a closed curve counts by its widest extent on screen, a taken-over shape's mark by that shape, a rule that ties no curve does not give way by C1; TC-3, TC-5 and V1 start where every mark is drawn (5 px/mm for the test sketch) and TC-5 checks the count of one |
| 0.12.2 | 2026-12-18 | as built (#229): Shift+click adds or takes out a sketch in either list, marked in both; at most two selected sketches are drawn (11 of the view's 24 layers each); the label is centred under the lowest corner and names the face in the core's words, such as Side 1 |
| 0.12.1 | 2026-12-17 | as built (#230): C6, S10 and the TC Givens as built — Pick a new source and picking a new face for a lost face also show the bodies; Sketch 1 is a rectangle on the Top plane that the extrude uses, the projecting tests use Sketch 2 drawn after it; E13 off has no frame or fill under the pointer |
| 0.10.37 | 2026-12-17 | as built (#37): TC-1 uses parts made in the project with named cuts (no library parts yet, C1 not verified); C8 for what is not listed, verified by TC-2 |
| 0.10.36 | 2026-12-17 | as built (#26): a group is one radius dimension and equal rules, a chamfer measured on a construction arc; one rule row per group, also for a chamfer; badges only while the shape is selected and no tool is on; colours after A and B; the refusal is said under the field; Own value offered beside Make equal; the panel above the rules |
| 0.10.34 | 2026-12-17 | as built (#25): the Guided · Standard switch in the hint bar under the view, following guided mode until chosen; the lines in the colour of defined sketch lines at 70 %; labels beside upright lines 4 px clear; the tests in Qt Test on the sketches they build |
| 0.10.29 | 2026-12-17 | as built (#191): TC-5 multiplies the limits by how many times slower the computer runs (timing::slower()), counts every card in the mean, holds the known slow cards to 3 s and does not judge times in the simulator |
| 0.10.28 | 2026-12-17 | as built (#221): audit of the clean-ups #179-#189, #177, #191, #217 and the known gaps #218-#220 |
| 0.10.27 | 2026-12-17 | as built (#191): the clash time, every way out and the note of a measured size are tested by clash_wishes.cards_in_time, every_way_out_holds and all_440 (with HACKCAD_LONG_TESTS=1) and ViewportDimensionTest::aMeasuredHeightFollows; the known slow clashes and 3/24 without a way out are listed by name |
| 0.10.26 | 2026-12-17 | as built (#177): the conflict card opens with the first way out and the other ways are looked for beside the window (R-SKT-023 C8 and TC-7, DLG-SKETCH-03 E7 and S3, A-API-1 P19 views read apart, A-UI-1 the card as LatestJob's second user) |
| 0.10.15 | 2026-12-16 | as built (#178): audit of the specification against the code at cdc21fa8; clauses, tests and prose of the card, naming, rebuild, dimension, files and shell as built |
| 0.10.13 | 2026-12-16 | as built (#24): the Dimension tool is usable; the menu, the keys, Esc, the units of labels and three decimal places in inches as the app shows them |
| 0.10.9 | 2026-12-16 | as built (#20): projected edges, their links and what happens when a source is lost |
| 0.10.8 | 2026-12-16 | as built (#19): the conflict card; several rules go together where no single one settles a clash, the other ways are in a menu of their own button, and the wording of the sentences and notes |
| 0.10.4 | 2026-12-15 | as built (#17): Constrain works, the filter keeps the marks of a conflict, the hint bar names the rules that fight, and the words of the list and the picker |
| 0.10.1 | 2026-12-15 | audit (#168): items brought in line with what is built; R-VIEW-015 gains C11 (size of the row, F-VIEW-1.AC13) and TC-3, R-SKT-012 TC-8 for C8 |
| 0.9.3 | 2026-12-15 | as built (#16): closing and adding tangents to splines, sizes that go to the corner of a fillet, what a trim leaves, IDs never used again, one undo step for each change, points on the mirror line, and how the five tools are used |
| 0.8.12 | 2026-12-15 | as built (#15): what moving the view, keys, undo, drags and closing do in the middle of a shape; the origin and existing points as snaps; regions found by the sketch solver |
| 0.8.11 | 2026-12-15 | as built (#14): what the sketch is attached to, how a lost face returns or never is replaced, faces without a name are refused, and S with nothing selected lets the next click pick |
| 0.8.6 | 2026-12-15 | as built (#161): TC-1 does not judge times in the simulator |
| 0.8.4 | 2026-12-15 | as built (#160): TC says how the time is measured, in batches, the best judged |
| 0.8.0 | 2026-12-15 | as built (#13): the benchmark comparison is a Python build test, build.benchmarks; the timing test is skipped in sanitizer and unoptimised builds |
| 0.2.0 | 2026-12-14 | Page created |
