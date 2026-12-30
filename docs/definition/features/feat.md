---
title: "Features: Modelling features"
def_version: 0.12.4
status: draft
updated: 2026-12-30
page_id: FEAT.FEAT
---

# Features: Modelling features

### F-FEAT-1 — Push-pull, extrude, revolve, sweep, loft

**Requires:** F-SKT-1

**Problem.** Members want the directness of SketchUp and Shapr3D, where a face is simply pulled, together with exact sizes that can be changed later.

**Change.** A closed region or a face is pushed, pulled, revolved, swept or lofted, by dragging or by typing. The result makes a new body, joins, cuts, or keeps the overlap. Every action becomes a step in the history whose numbers can be changed or named. If the same shape exists twice, such as two T-track slots, HackCAD offers to do both at once.

**F-FEAT-1.UC-1 — Push a shape or a face into a solid**

**Actor:** any member.

**Precondition:** a closed region or a solid face exists.

**Goal:** get a solid, a pocket or a thicker part of an exact size.

**Outcome:** the solid changes as intended and the action is a step that can be edited.

**F-FEAT-1.UC-2 — Make a turned, swept or blended shape**

**Actor:** a member making a leg, a trim or an adapter.

**Precondition:** a profile exists, with an axis, a path or a second profile.

**Goal:** make a shape that a straight extrude cannot.

**Outcome:** a solid follows the profile, and changes when the profile does.

### F-FEAT-2 — Live ghost preview

**Requires:** F-FEAT-1

**Problem.** Novices cannot predict what "taper 3°" or "intersect" will do. A dialog that shows the result only after OK turns each step into trial and error.

**Change.** Every solid tool shows a ghost of its result from the first input, and the ghost follows each drag and each keystroke within a tenth of a second. Dragging into the body becomes a cut. A value that cannot work turns the ghost red and says why. Nothing is final until the member commits.

**F-FEAT-2.UC-1 — Try a value before accepting it**

**Actor:** any member using a solid tool.

**Precondition:** a tool is active with something selected.

**Goal:** find the right value by eye or by number.

**Outcome:** the committed solid matches the ghost, or the tool is cancelled and nothing has changed.

### F-FEAT-3 — Fillet and chamfer edge groups

**Requires:** F-FEAT-2, F-HIST-2

**Problem.** Rounding is the step that fails most often in kernels like Open CASCADE, and the one that breaks most when the model changes. Members also end up with dozens of fillet steps, each with its own number.

**Change.** One step holds all edges, sorted into groups A, B, C, each with one value or parameter. Picking one edge takes the whole smooth chain. Chamfers can be set by distance and angle, so an underside that prints without supports is one entry. Corners where different rounds meet can be blended smoothly. When a round cannot be built, HackCAD names the edge and offers a size that fits, or a chamfer.

**F-FEAT-3.UC-1 — Round edges in groups**

**Actor:** a member finishing a part.

**Precondition:** a solid with edges to round.

**Goal:** give several sets of edges their own radius in one step.

**Outcome:** all edges are rounded; changing a group's value changes all its edges.

**F-FEAT-3.UC-2 — Bevel an edge to an exact slope**

**Actor:** a member designing for printing without supports.

**Precondition:** a solid with an overhanging edge.

**Goal:** set the slope directly.

**Outcome:** the edge is bevelled at the typed distance and angle.

### F-FEAT-4 — Shell, draft, two-part enclosure

**Requires:** F-FEAT-2, F-FEAT-7, F-HIST-2

**Problem.** Splitting a case before hollowing it, or adding the lip before either, gives a part that cannot be closed. A member finds that out late. Two-layer shells, which hide clips and screws, take a dozen manual steps.

**Change.** Shell hollows a body to an even wall and can make a second inner layer, with ribs between the two. Draft tilts walls for moulds and castings. The two-part enclosure is one guided action that shells, splits and adds the lip in the right order, with wall, split height and lip fit in one place.

**F-FEAT-4.UC-1 — Hollow a body**

**Actor:** a member making a bin or a housing.

**Precondition:** a solid body.

**Goal:** an even wall with the right faces open.

**Outcome:** a hollow body with the typed wall, and with two layers if asked for.

**F-FEAT-4.UC-2 — Tilt walls for release**

**Actor:** a member preparing a casting pattern or a mould.

**Precondition:** a body with walls parallel to the pull direction.

**Goal:** give those walls a small slope.

**Outcome:** the picked walls lean by the typed angle and the others are unchanged.

**F-FEAT-4.UC-3 — Make a two-part case in one go**

**Actor:** a novice building an enclosure.

**Precondition:** a solid body in the outer shape of the case.

**Goal:** two hollow halves that lock together.

**Outcome:** two bodies with a matching lip and groove, and the fit taken from the printer.

### F-FEAT-5 — Holes and threads

**Requires:** F-FEAT-2, F-HIST-2, F-PRM-2

**Problem.** Members look up clearance and tap-drill sizes in charts, or guess, and find the mistake with the screw in hand.

**Change.** The member picks the hole type and the screw or insert, and the sizes follow. Six types cover screws, inserts and adjustment slots. Threads can be a light marking on the model, which is fast, or real geometry for printing. Holes are placed by coordinates, on sketch points, or centred on existing edges, and follow when those move.

**F-FEAT-5.UC-1 — Make a hole for a chosen screw or insert**

**Actor:** any member.

**Precondition:** a solid with a flat face.

**Goal:** a hole that fits the hardware at hand.

**Outcome:** the hole has the right diameters and depth, and changes when another size is chosen.

### F-FEAT-6 — Patterns, mirror, multi-body

**Requires:** F-FEAT-2, F-HIST-2, F-PRM-1

**Problem.** Copying by hand breaks the link to the original, so one change must be made many times. Earlier drafts let Mirror turn a motor end into an idler end by itself, and members did not expect that.

**Change.** Patterns repeat steps or bodies in lines, circles and along paths, with counts that can be parameters, including zero. Mirror makes a matching copy on the other side and nothing more; the copy follows the original. "Make this an idler end" is its own action. A part can hold several bodies, which can be joined, cut or intersected.

**F-FEAT-6.UC-1 — Repeat a step or a body**

**Actor:** a member making a baseplate, vents or a bolt circle.

**Precondition:** one instance exists.

**Goal:** an exact number of equal copies, driven by parameters.

**Outcome:** the copies sit at the right spacing and follow the original.

**F-FEAT-6.UC-2 — Mirror a part or a step**

**Actor:** a member making left and right parts.

**Precondition:** one side exists and there is a plane between the sides.

**Goal:** a matching copy on the other side.

**Outcome:** the copy matches and follows later changes.

**F-FEAT-6.UC-3 — Turn a mirrored motor end into an idler end**

**Actor:** a member building a belt drive.

**Precondition:** a mirrored copy of a motor mount exists.

**Goal:** replace the motor holes by a slot for the idler.

**Outcome:** the copy has the tension slot and everything else still follows the original.

**F-FEAT-6.UC-4 — Combine bodies**

**Actor:** a member with bodies that belong together.

**Precondition:** a part holds at least two bodies.

**Goal:** one body, or one body cut by another.

**Outcome:** the bodies are combined in a step that can be edited.

### F-FEAT-7 — Split a body

**Requires:** F-FEAT-2, F-FEAT-5, F-HIST-2

**Problem.** Parts are larger than the printer's bed, or need to open. Cutting a part by hand and adding pins that line up on both sides takes many steps, and one late change breaks them.

**Change.** Split cuts a body on a plane and can add pins, dovetails or screw bosses on both sides in the same step, with the clearance of the member's printer. The step stays editable, so moving the plane or adding a pin updates both pieces.

**F-FEAT-7.UC-1 — Split a body for printing**

**Actor:** a member with a part that is too big or must open.

**Precondition:** a body and a plane through it.

**Goal:** two pieces that print well and line up when assembled.

**Outcome:** two bodies with matching pins, dovetails or bosses; the split can be moved later.

### F-FEAT-8 — Fits and sockets on features

**Requires:** F-FEAT-1, F-FEAT-5, F-PRM-2

**Problem.** Every printer needs its own gap. Members type 0.2 in one place and 0.3 in another, print, sand and print again.

**Change.** The member says how a part should feel: drops in, turns, slides or is pressed. HackCAD sizes the hole from the part plus the allowance of the printer. A socket takes the shape of the part it holds. An enlarged section shows the gap, which is too small to see otherwise. A test ring checks it before a long print, and the result is saved to the printer, so every later fit is right.

**F-FEAT-8.UC-1 — Make a hole or pocket that fits a part**

**Actor:** a member joining printed and bought parts.

**Precondition:** the part to hold is in the model and a printer is chosen.

**Goal:** a hole or socket with the right feel.

**Outcome:** the opening is the part's size plus the fit, and follows both.

**F-FEAT-8.UC-2 — Tune a fit for a printer**

**Actor:** a member with a new printer or filament.

**Precondition:** a fit is in use.

**Goal:** find the value that works on that machine.

**Outcome:** the tested value is stored with the printer and used everywhere.

### F-FEAT-9 — Edge profile

**Requires:** F-FEAT-1, F-FEAT-8

**Problem.** Sketching a profile on a plane through an edge and then sweeping it uses two tools and two ideas that are new to most members.

**Change.** The member draws a profile once, picks the edges, and HackCAD runs it around them as a cut, a join or a new body. The same profile can be used again with a fit, which is how a Gridfinity base, foot and lip always match. Roundovers and ogees on furniture work the same way.

**F-FEAT-9.UC-1 — Run a profile around edges**

**Actor:** a member making a stacking lip, a base or a roundover.

**Precondition:** a profile is sketched and a body has edges.

**Goal:** the same shape along every picked edge.

**Outcome:** the edges carry the profile, and follow when it is redrawn.

### F-FEAT-11 — Decoration: import, emboss, engrave, scales

**Requires:** F-FEAT-1, F-FEAT-2, F-XCH-4, F-SKT-9

**Problem.** Lettering, logos and rulers are what make a part look finished, and the hardest to draw by hand. Members draw them in Illustrator and then cannot get them onto the part at the right size.

**Change.** SVG and DXF drawings drop onto a face at a typed size. Text and artwork can be raised or sunk, on flat and curved faces, and stay editable. Measuring scales are generated with ticks and numbers from a zero point. A fence scale for router tables has the right direction and zero by default.

**F-FEAT-11.UC-1 — Put text or artwork on a part**

**Actor:** a member labelling or decorating a part.

**Precondition:** a solid face, and text or a drawing file.

**Goal:** raised or sunk lettering or artwork of an exact size.

**Outcome:** the face carries the shape at the typed height or depth, and the text can still be changed.

**F-FEAT-11.UC-2 — Engrave a scale**

**Actor:** a woodworker making a router table.

**Precondition:** a top with a bit opening.

**Goal:** rules that read the distance from bit to fence directly.

**Outcome:** the scales are engraved with zero at the bit.

### F-FEAT-12 — Print features: snap fit, living hinge, diffuser, lip

**Requires:** F-FEAT-7, F-FEAT-8, F-PRT-1

**Problem.** Clips, hinges, springs and light windows decide whether a printed case is pleasant to use. Their sizes depend on the printer, and members copy them from the web and hope.

**Change.** Snap fits, living hinges and zigzag springs are ready-made steps that take two bodies and a few plain values, with gaps and thin sections from the printer's profile. A diffuser closes an opening with a thin translucent body. A lip can be added to halves that were split earlier.

**F-FEAT-12.UC-1 — Add a clip, hinge or spring between two bodies**

**Actor:** a member designing a printed case or toy.

**Precondition:** two bodies that should clip, bend or spring back.

**Goal:** a working printed mechanism without metal parts.

**Outcome:** both bodies have matching geometry sized for the printer.

**F-FEAT-12.UC-2 — Close a window with a diffuser**

**Actor:** a member putting LEDs behind a window.

**Precondition:** an opening in a body.

**Goal:** a thin window that spreads the light.

**Outcome:** a separate translucent body sits in the opening with a press-fit gap.

**F-FEAT-12.UC-3 — Add a lip to halves that are already split**

**Actor:** a member whose case halves do not line up.

**Precondition:** two bodies that meet on one plane.

**Goal:** make the halves locate on each other.

**Outcome:** one half has a lip and the other a matching groove.

## Revision history

| Version | Date | Change |
|---|---|---|
| 0.12.4 | 2026-12-30 | #402 audit: raised and sunk text comes from sketch text (requires F-SKT-9) |
| 0.11.2 | 2026-12-22 | definition audit 10: measurable bars, built behaviour of #55 #57 #61 #64 #67 #71 #115 #136, missing requires (#320) |
| 0.10.2 | 2026-12-20 | as built: shell, draft, split, fit, edge profile, conditions and final-result acceptance criteria made measurable (#292); as built: draft pull plane, 12 ribs, red preview instead of refusal, toolbar wording (#292) |
| 0.7.1 | 2026-12-18 | as built (#254): Revolve takes the X, Y or Z line of the origin in the profile's plane and the sketch's own x and y as its axis; they are drawn while Revolve is open, lit under the pointer and named in the panel, and a click that takes nothing says why in the hint bar |
| 0.5.1 | 2026-12-18 | definition audit: criteria brought in line with what is built (#232) |
| 0.3.1 | 2026-12-14 | Measurable acceptance criteria for F-TYPE-2 AC3, F-VIEW-6 AC1, F-CAM-7 AC1; F-FEAT-1 requires F-SKT-1 (audit, #146) |
| 0.2.0 | 2026-12-14 | Page created |
| 0.11.2 | 2026-12-22 | definition audit 10: measurable bars, built behaviour of #55 #57 #61 #64 #67 #71 #115 #136, missing requires (#320) |
| 0.10.2 | 2026-12-20 | as built: shell, draft, split, fit, edge profile, conditions and final-result acceptance criteria made measurable (#292); as built: draft pull plane, 12 ribs, red preview instead of refusal, toolbar wording (#292) |
| 0.7.1 | 2026-12-18 | as built (#254): Revolve takes the X, Y or Z line of the origin in the profile's plane and the sketch's own x and y as its axis; they are drawn while Revolve is open, lit under the pointer and named in the panel, and a click that takes nothing says why in the hint bar |
| 0.5.1 | 2026-12-18 | definition audit: criteria brought in line with what is built (#232) |
| 0.3.1 | 2026-12-14 | Measurable acceptance criteria for F-TYPE-2 AC3, F-VIEW-6 AC1, F-CAM-7 AC1; F-FEAT-1 requires F-SKT-1 (audit, #146) |
| 0.2.0 | 2026-12-14 | Page created |
