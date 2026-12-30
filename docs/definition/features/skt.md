---
title: "Features: Sketching"
def_version: 0.12.4
status: draft
updated: 2026-12-30
page_id: FEAT.SKT
---

# Features: Sketching

### F-SKT-1 — Sketch on any face or plane

**Requires:** F-APP-1, F-VIEW-1

**Problem.** In most CAD programs a newcomer must create and position a plane before drawing anything, and the drawing is left behind when the model changes.

**Change.** Any flat face can be drawn on: one of your own body, of another body, or of a bought part such as a motor or a rail. So can the Top, Front and Right planes, which can be chosen by name when nothing is selected, even where the model hides them. The sketch's origin is at the centre of the face, the view turns to face it, and the sketch follows the face when an earlier size changes. If the face disappears, the sketch is kept and flagged, never deleted.

When a face is too small to draw on or faces away, HackCAD offers a plane through it instead. A curved face offers a tangent plane at the point you picked, or a projected sketch.

Select a finished sketch, in the model tree or the Sketches tab, and the 3D view shows where it lies: its plane around its shapes, its shapes, and which way an extrude from it would go. You can see where the next step will happen before you choose it. Clicking the sketch where it is drawn keeps it selected, as clicking any other thing in the view does. A click or a box on empty space beside it keeps it too, so that a stray click does not lose it; pick something else, press Esc or Shift+click it to let it go.

While drawing, the solid model can be hidden with one click and shown again with the next. The model still follows every change you make in the sketch, so it is up to date when it comes back.

While a sketch is open the axes stay in the view: the red X, green Y and blue Z lines of the origin where they lie in the sketch's plane, and the sketch's own two axes through its origin. Only the grey reference planes are left out, so the picture is not crowded but you can always see where zero is.

**Only the sketch can be picked (SRC-44).** While a sketch was open, a click beside its shapes could select a face of the part behind it, which means nothing there. Now the model is only a background while drawing: it can be seen, and it can be referred to with the tools made for that, but a click does not select it. The face the sketch lies on is tinted, so it is plain where one is drawing.

**F-SKT-1.UC-1 — Draw on a face of the model**

**Actor.** A member with a part, or a bought part, already in the project.

**Precondition.** The project has at least one flat face or plane to draw on.

**Goal.** Draw a shape exactly where it belongs on the model.

**Outcome.** The new sketch sits on the chosen face with its origin at the face's centre. It moves with the face when the model is edited, and it is kept and flagged if the face is ever lost.

**F-SKT-1.UC-2 — Draw where no usable face exists**

**Actor.** A member who picks a face that is narrow, turned away or curved.

**Precondition.** The picked face cannot carry a useful sketch.

**Goal.** Start the drawing at that place without learning about datum planes.

**Outcome.** The member accepts an offered plane through the face, or a plane tangent to it, and is drawing on it. No separate plane had to be built.

### F-SKT-2 — Sketch tools

**Requires:** F-SKT-1

**Problem.** A part starts as a flat outline. Drawing it line by line, then repairing gaps and copies by hand, is where beginners lose most of their time.

**Change.** HackCAD draws the shapes makers use directly: lines, arcs, circles, rectangles from a corner or the centre, slots, polygons, ellipses and splines. Sizes can be typed while drawing. Corners can be rounded, outlines offset, stray pieces trimmed, and shapes mirrored, or repeated in a row, a grid or a circle. Mirrored, offset and patterned shapes keep following the original.

Closed shapes shade, which shows that they can be pushed or pulled into a solid. A helper (construction) line guides other geometry without making a face.

**Shapes keep what they were drawn with (SRC-41).** Testers found the number of sides of a polygon hard to set: that the fields beside the pointer take typing was not obvious, and a wrong count could only be fixed by drawing again. A polygon now keeps its number of sides and its width as properties, shown when it is selected and changeable at any time. The fields while drawing look like fields, say that they take typing, and the number of sides can be stepped with the arrow keys or small − and + buttons.

**Turning a polygon (SRC-44).** Which way a polygon points could only be chosen while drawing it. Its angle is now a property like its number of sides and its width, so a hexagon for a nut can be set flat side up or corner up afterwards.

**F-SKT-2.UC-1 — Draw a closed outline at exact sizes**

**Actor.** A member drawing the first shape of a part.

**Precondition.** A sketch is open.

**Goal.** Get a closed outline with the sizes written on a napkin sketch.

**Outcome.** The outline has the typed sizes, is shown as a closed region, and can be made solid.

**F-SKT-2.UC-2 — Build a shape from copies**

**Actor.** A member whose part is symmetrical or repeats itself.

**Precondition.** One half, one outline or one hole is already drawn.

**Goal.** Draw it once and get the other half, the parallel outline or the row of holes.

**Outcome.** The copies exist and follow the original when it changes.

### F-SKT-3 — Constraints in plain words

**Requires:** F-SKT-2

**Problem.** The biggest trouble members have with FreeCAD is not knowing which rules exist, what is still free, and why a sketch suddenly refuses an edit.

**Change.** HackCAD answers the first question on screen all the time. Obvious rules are added as you draw, and each shows a small mark beside its geometry. A list names every rule in plain words, such as "Top edge is horizontal", and any rule can be hidden or removed there. If you cannot remember what a rule is called, select the items and HackCAD lists only the rules that make sense for them.

Free geometry is blue with open handles, and fully defined geometry is black with solid handles, so the state also reads without colour.

Zoomed far out, a sketch with many rules turns into a heap of overlapping marks. The marks then give way: those whose geometry is too small on screen to read are left out, nothing is drawn over another mark or label, and a line in the hint bar says how many are left out. The marks of rules that fight stay, and everything comes back as you zoom in. Leaving a mark out never changes a rule.

Pointing at a rule shows what it holds: that geometry stands out clearly and the rest of the sketch steps back, so the member sees it at a glance (SRC-38).

**F-SKT-3.UC-1 — Make a sketch keep its shape**

**Actor.** A member who wants lines to stay level, equal or centred.

**Precondition.** A sketch with some geometry is open.

**Goal.** Tell the sketch which relationships must hold.

**Outcome.** The rules are in force and marked. Most were added while drawing, and the rest were picked from a short list that fits the selection.

**F-SKT-3.UC-2 — Find out why a sketch behaves as it does**

**Actor.** A member, often opening someone else's sketch.

**Precondition.** The sketch has rules.

**Goal.** See every rule and take out the one that is in the way.

**Outcome.** The member has read the rules in plain words and removed or hidden the ones they chose.

### F-SKT-4 — Degrees of freedom shown

**Requires:** F-SKT-3

**Problem.** A sketch that moves unexpectedly is confusing, and "3 degrees of freedom" does not tell a beginner what to do about it.

**Change.** Select something blue and arrows show the directions in which it can still move. A short sentence names what is missing, for example "2 things free: height, position". Lock position pins the sketch to the origin, or to geometry projected from the model, in one step.

A partly free sketch is not an error: it can be used to make solids like any other.

**F-SKT-4.UC-1 — Finish defining a sketch**

**Actor.** A member with a partly blue sketch.

**Precondition.** Some geometry can still move.

**Goal.** Learn what is free and fix it, or decide to leave it.

**Outcome.** Either every line has a size and a position and the sketch is fully defined, or the member goes on with a sketch they know is partly free.

### F-SKT-5 — Conflict card

**Requires:** F-SKT-3, F-SKT-4

**Problem.** Other programs refuse a rule with an error about over-constraining, or turn the whole sketch red. The member cannot tell which rules disagree.

**Change.** When a new rule or size disagrees with the ones already there, HackCAD marks the items involved and says what disagrees, in words: "Width is 50, but the two halves are 30 + 30 = 60". It offers to keep the new value and remove the clashing rule, to keep the old value, or to show the new one as a reference in grey brackets that nothing depends on. Nothing changes until one is picked.

A rule that only repeats what is already true is dropped with a brief note.

**F-SKT-5.UC-1 — Settle two rules that disagree**

**Actor.** A member adding a rule or a size.

**Precondition.** The new rule cannot hold together with the rules already in the sketch.

**Goal.** Understand the clash and decide which rule wins.

**Outcome.** The sketch holds the rules the member chose, and it is consistent again.

### F-SKT-6 — Project model edges and part features

**Requires:** F-SKT-1, F-SKT-3, F-HIST-2

**Problem.** Parts must fit bought parts. Measuring a motor's hole pattern and typing it again is slow, and the copy is wrong the moment the motor changes.

**Change.** Project copies edges or whole faces of other bodies into the sketch, linked to their source. Change the rail or the motor, and the copied shape follows. The sketch can be dimensioned and constrained against it.

Some features are hard to click, such as a slot deep inside a profile. The part's named features can therefore also be picked from a list, for example the two outer V-slots or the nut's mounting holes.

**F-SKT-6.UC-1 — Fit a new part to an existing one**

**Actor.** A member designing a bracket or plate around a bought part.

**Precondition.** The other part is in the project and a sketch is open.

**Goal.** Use the other part's real outline and holes in the sketch.

**Outcome.** The outline and holes are in the sketch at their true positions and follow the other part when it changes.

**F-SKT-6.UC-2 — Pick features by name**

**Actor.** A member who needs holes or slots that are hidden or small.

**Precondition.** The other part has named features.

**Goal.** Choose the right feature without hunting for its edges.

**Outcome.** The chosen features are in the sketch, linked to the part.

### F-SKT-7 — Corners panel

**Requires:** F-SKT-3, F-SKT-8, F-PRM-1

**Problem.** A case with gentle top corners, big grip corners and one tight corner is the kind of shape where members end up deleting fillets and starting again.

**Change.** Every closed shape offers its corners as a set. Corners in one group share a letter, a colour and one value, so they can never drift apart. Presets group them all the same, top and bottom, left and right, by diagonals, or each on its own. One corner can be broken out, corners can be made equal again, and each group can be round, chamfered or sharp.

A value can be a number, a parameter or a formula. When a radius is too big for its side, HackCAD says what the largest fitting value is, for example 52.5 for two corners on a 105 mm side.

**F-SKT-7.UC-1 — Give a case outline its corners**

**Actor.** A member shaping an enclosure, plate or lid.

**Precondition.** The outline is closed.

**Goal.** Set different corner sizes for different pairs, and be able to change them later.

**Outcome.** Each group has its own named or typed value, equal corners stay equal, and no other size has moved.

### F-SKT-8 — Dimensions and dimension styles

**Requires:** F-SKT-3, F-SKT-5, F-PRM-1

**Problem.** Angles are where members most often get the wrong number, such as 75° instead of 105°. Dimensions scattered over a shape make a sketch hard to read.

**Change.** One tool places every kind of dimension and works out which kind is meant from what is clicked. For an angle it shows all four candidates first, so the right one is chosen before it is placed; it can be switched later without the geometry jumping. A distance to a slot goes to the slot's centre line, because that is the number a maker knows.

Dimensions are drawn as on a technical drawing: outside the shape, stacked so they never overlap, with equal features dimensioned once. Beginners see names with values ("r_corner = R12"). Experienced members can switch to plain drafting text, and drawings always use it.

A shape that already has a size is not given a second one (SRC-38). Picking a line that already has its length offers that length to change, and a size that the other sizes already decide is shown in brackets before it is placed and only measures. So the Dimension tool itself never sets up a clash; the conflict card is left for the clashes that only a typed value or a new rule can make.

**F-SKT-8.UC-1 — Set an angle and its lengths**

**Actor.** A member drawing a bracket or a sloped panel.

**Precondition.** The outline is drawn.

**Goal.** Set the intended angle and sizes, and read what follows from them.

**Outcome.** The chosen angle and lengths drive the shape, and anything measured from them is shown as a reference in brackets.

**F-SKT-8.UC-2 — Read a sketch's sizes at a glance**

**Actor.** A member reviewing a sketch, or one used to technical drawings.

**Precondition.** The sketch is dimensioned.

**Goal.** Read every size without opening anything else, in the style the member prefers.

**Outcome.** Every size is legible, none is repeated, and the style is the reader's own choice.

### F-SKT-9 — Sketch text

**Requires:** F-SKT-2

**Problem.** Panels need labels and toys need names. Importing lettering from a drawing program is an extra tool to learn, and the words can no longer be edited.

**Change.** Text is a sketch tool: click, type, pick a font and a height. The letters become outlines that can be engraved, raised or cut through. The words stay editable, so correcting a label updates the part. The outlines are stored in the project, so it looks the same on a computer that does not have the font.

This feature covers text only. Curves from equations are planned for after 1.0.

**F-SKT-9.UC-1 — Label a panel**

**Actor.** A member making a control panel or a nameplate.

**Precondition.** A sketch is open on the face to be labelled.

**Goal.** Put readable words on the part.

**Outcome.** The words are closed outlines at the chosen size, ready to be engraved or raised, and can still be edited.

### F-SKT-10 — Sketch reuse: Sketches panel, Copy, reference overlays

**Requires:** F-SKT-1, F-SKT-3, F-HIST-3

**Problem.** The same hole pattern or opening is needed on two parts. Redrawing it invites mistakes, and in other programs a copied sketch is hard to move and may become part of the model without warning.

**Change.** One list shows every sketch in the project with its picture, its part and its use count. A sketch can be used again as an independent copy that is placed like a library part: pick a face, pick an anchor, then drag, turn in 90° steps or mirror.

When a sketch is brought into the one being edited, HackCAD always asks what is meant. "Add to this sketch" copies the lines to edit. "Show as reference" shows them in violet dashes labelled REF, to line up with but never part of the sketch.

**F-SKT-10.UC-1 — Start from a shape that already exists**

**Actor.** A member who needs a shape drawn earlier in the project.

**Precondition.** The project has at least one other sketch.

**Goal.** Find it and place a copy where it is needed.

**Outcome.** An independent copy sits on the chosen face at the chosen anchor and can be changed freely.

**F-SKT-10.UC-2 — Line a part up with another part's openings**

**Actor.** A member fitting a board to a case, or a lid to a box.

**Precondition.** A sketch is open, and the other part's sketch exists.

**Goal.** See and use the other shape without copying it.

**Outcome.** The member's geometry is constrained to the reference, and nothing of the reference is in the sketch or its exports.

### F-SKT-11 — Linked and interface sketches

**Requires:** F-SKT-10, F-FEAT-8

**Problem.** Two parts that must match drift apart when each has its own copy of the shape. A changed peg no longer fits its socket.

**Change.** A sketch can be used as a linked instance: a read-only copy that follows its source. A chain chip shows where it comes from, editing the source says how many parts will change, and Unlink turns an instance into a normal copy. A link that would loop back on itself is refused with the reason.

For a join between two parts, such as a dovetail, a peg and socket or a lid lip, the sketch belongs to the joint. It is drawn once; one part gets it added and the other gets it cut, larger by the fit clearance on each side. Change the shape and both parts follow.

**F-SKT-11.UC-1 — Share one shape between several parts**

**Actor.** A member with the same hole pattern on several parts.

**Precondition.** The shape is drawn once, in one part.

**Goal.** Use it in the other parts and keep them all in step.

**Outcome.** Every linked part follows the source. A part that must differ has been unlinked on purpose.

**F-SKT-11.UC-2 — Make two parts that fit each other**

**Actor.** A member joining two printed or routed parts.

**Precondition.** A joint connects the two parts.

**Goal.** Draw the join once and have both sides match, with room to fit.

**Outcome.** One part carries the shape and the other its clearance-fitted counterpart, and both change together.

### F-SKT-12 — Sketch rulers and origin

**Requires:** F-SKT-1, F-SKT-3

**Problem.** A sketch shows its grid, but not what the lines are worth, so the only way to know where something is, is to dimension it. And every measurement counts from the point where the plane or face puts zero, which is rarely the point the maker thinks from.

**Change.** Small labels along the left and bottom edges of the sketch give the coordinate of each grid line, in the sketch's own axes and the project's units. Every sketch has an origin, at first the 0,0 of its plane (the centre of the face for a sketch on a face). Choose another point as the origin, by clicking it or typing its coordinates, and the labels, typed coordinates and dimensions to the origin all count from it; a small mark shows where it is. Nothing in the sketch moves when the origin does, and resetting brings back the plane's own 0,0.

**F-SKT-12.UC-1 — Measure from a point of my own**

**Actor.** A member drawing parts to a plan whose measurements start from one corner.

**Precondition.** A sketch is open, on a plane or a face.

**Goal.** Read and place things from the point where the plan puts zero, without doing sums.

**Outcome.** The edges of the view read the coordinates of the grid lines, the member has set the corner of the plan as the origin, the labels now count from it, and dimensions to the origin read from it. The shapes did not move, and the origin is still there when the project is opened again.

### F-SKT-13 — Library part shapes in a sketch

**Requires:** F-SKT-1, F-SKT-3, F-SKT-10, F-LIB-1

**Problem.** A pocket for a nut or an opening for a motor has to match a part whose dimensions the library already knows. Yet to draw it, a maker has to look the dimensions up again and type them into the sketch, or keep a list of them.

**Change.** With a sketch open, choose a part and its size in the library, choose the side it is seen from, and put its shape into the sketch. As a copy it comes with its rules and sizes, so a hexagon for a nut is a proper hexagon that only has to be put in its place. As a reference it only shows where the part would be. Seen from the side, the same nut gives the slot for one that stands on edge. The part itself is not added to the project.

**F-SKT-13.UC-1 — Make a pocket for a nut**

**Actor.** A member designing a printed part that holds a bought one.

**Precondition.** A sketch is open, and the library has the part.

**Goal.** Get the outline of the part, at its size and from the right side, into the sketch without knowing its dimensions.

**Outcome.** The sketch holds the outline at its true size, in the place and at the angle the member wants, ready to be cut. The project has no additional part.

## Revision history

| Version | Date | Change |
|---|---|---|
| 0.12.4 | 2026-12-30 | #402 audit: text height is the height of a capital H, as built; #402 audit: a sketch pattern repeats in a row, a grid or a circle, as built |
| 0.12.1 | 2026-12-25 | AC6 from the built references: loop refused, lost source marked (#354); AC11: a polygon whose direction another rule sets cannot be turned, as built (#354); AC8 measurable: how the geometry of a hovered rule is drawn (#354); AC8: placing, turning and mirroring the shape, as built (#354) |
| 0.12.0 | 2026-12-25 | Only the sketch can be picked while it is open, and its face is shown: C10, C11, AC12, AC13 (#337); A polygon's angle can be changed after it is drawn: C6, AC10 (#338) |
| 0.11.0 | 2026-12-20 | axes stay visible while a sketch is open (C9, AC11); rulers and the sketch origin are F-SKT-12 (#298 #299 #300, SRC-43); New F-SKT-12: Sketch rulers and origin |
| 0.10.1 | 2026-12-19 | definition audit (#278): AC10 names the selection box as Shift + drag, as SRC-41 built it |
| 0.9.0 | 2026-12-19 | SRC-41 (#269): names for parts and sketches (F-APP-6); a polygon keeps its sides as a property and typed fields are plain (F-SKT-2 C6 C7 AC8 AC9); sideways scroll pans, plain drag orbits, Option+drag pans, Shift+drag boxes (F-VIEW-1 C6 C11 AC6 AC16) |
| 0.8.0 | 2026-12-18 | SRC-40 (#257): a click or a box beside a selected sketch, on anything that is not a part, keeps it selected and shown; only another pick, Shift+click, Esc or the lists end it (AC10) |
| 0.6.0 | 2026-12-18 | SRC-38 (#240): clicking a sketch where the view shows it keeps it selected (AC10); SRC-38 (#244): an origin plane is offered by name when nothing, or a body, is selected (AC9); SRC-38 (#239): never a second size where the sketch has one or its other sizes give it (C8, AC10, AC11, N3); SRC-38 (#241): a hovered rule's geometry stands out at a glance, in every theme and without colour (AC8) |
| 0.5.1 | 2026-12-18 | definition audit: criteria brought in line with what is built (#232) |
| 0.5.0 | 2026-12-17 | SRC-37 (#228 #229 #230): marks give way when the sketch is small on screen; a selected sketch shows where it lies; bodies can be hidden while sketching |
| 0.4.6 | 2026-12-17 | definition audit: F-SKT-5 AC5 and AC8 as built (first way at once, others beside; slowest clash 4.7 s), F-APP-5 AC5 at wide letters, F-APP-2 AC4 measured (#221) |
| 0.4.5 | 2026-12-16 | F-SKT-5 C5: only the 3 s bar, no claim about the window while it waits (#178) |
| 0.4.4 | 2026-12-16 | built since #168 (#18 #19 #22 #24 #27 #28 #177): measurable bars for the conflict card, naming, background rebuild and dimension values; F-SKT-6 requires F-HIST-2 (#178) |
| 0.2.0 | 2026-12-14 | Page created |
| 0.12.1 | 2026-12-25 | AC6 from the built references: loop refused, lost source marked (#354); AC11: a polygon whose direction another rule sets cannot be turned, as built (#354); AC8 measurable: how the geometry of a hovered rule is drawn (#354); AC8: placing, turning and mirroring the shape, as built (#354) |
| 0.12.0 | 2026-12-25 | Only the sketch can be picked while it is open, and its face is shown: C10, C11, AC12, AC13 (#337); A polygon's angle can be changed after it is drawn: C6, AC10 (#338) |
| 0.11.0 | 2026-12-20 | axes stay visible while a sketch is open (C9, AC11); rulers and the sketch origin are F-SKT-12 (#298 #299 #300, SRC-43); New F-SKT-12: Sketch rulers and origin |
| 0.10.1 | 2026-12-19 | definition audit (#278): AC10 names the selection box as Shift + drag, as SRC-41 built it |
| 0.9.0 | 2026-12-19 | SRC-41 (#269): names for parts and sketches (F-APP-6); a polygon keeps its sides as a property and typed fields are plain (F-SKT-2 C6 C7 AC8 AC9); sideways scroll pans, plain drag orbits, Option+drag pans, Shift+drag boxes (F-VIEW-1 C6 C11 AC6 AC16) |
| 0.8.0 | 2026-12-18 | SRC-40 (#257): a click or a box beside a selected sketch, on anything that is not a part, keeps it selected and shown; only another pick, Shift+click, Esc or the lists end it (AC10) |
| 0.6.0 | 2026-12-18 | SRC-38 (#240): clicking a sketch where the view shows it keeps it selected (AC10); SRC-38 (#244): an origin plane is offered by name when nothing, or a body, is selected (AC9); SRC-38 (#239): never a second size where the sketch has one or its other sizes give it (C8, AC10, AC11, N3); SRC-38 (#241): a hovered rule's geometry stands out at a glance, in every theme and without colour (AC8) |
| 0.5.1 | 2026-12-18 | definition audit: criteria brought in line with what is built (#232) |
| 0.5.0 | 2026-12-17 | SRC-37 (#228 #229 #230): marks give way when the sketch is small on screen; a selected sketch shows where it lies; bodies can be hidden while sketching |
| 0.4.6 | 2026-12-17 | definition audit: F-SKT-5 AC5 and AC8 as built (first way at once, others beside; slowest clash 4.7 s), F-APP-5 AC5 at wide letters, F-APP-2 AC4 measured (#221) |
| 0.4.5 | 2026-12-16 | F-SKT-5 C5: only the 3 s bar, no claim about the window while it waits (#178) |
| 0.4.4 | 2026-12-16 | built since #168 (#18 #19 #22 #24 #27 #28 #177): measurable bars for the conflict card, naming, background rebuild and dimension values; F-SKT-6 requires F-HIST-2 (#178) |
| 0.2.0 | 2026-12-14 | Page created |
