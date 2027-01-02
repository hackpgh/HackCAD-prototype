---
title: "Requirements: Modelling features"
spec_version: 0.21.4
status: draft
updated: 2026-12-30
page_id: REQ.FEAT
---

# Requirements: Modelling features

### R-FEAT-001 — Extrude a profile and make its mesh

**Requirement.** The kernel adapter turns a flat closed outline, which may have holes, into a solid by moving it along a direction. An open outline, one that crosses itself, or a distance of 0.001 mm or less gives an error instead of a shape, and so does a hole in the wrong place or a size that makes no sense. For the screen it makes a triangle mesh and edge lines that stay within a chosen distance and angle of the true surface, and it says for every triangle and line which face or edge it belongs to, so that hovering and clicking work. On round faces that lean, or that another solid cuts, the mesh can now and then be coarser than was asked; the shading hides it, because every corner carries the direction of the true surface. It also measures volume, area, bounding box and counts, which the tests rely on. No Open CASCADE type is visible outside the adapter.

**Rationale.** This is the first geometry in the project and proves the chain from core to screen (SRC-29#p2). Hiding the kernel behind the adapter allows it to be replaced later (SRC-17#p3).

**Verification.** A box, a plate with a hole and faulty outlines are tested on macOS, Linux and Windows.

---

### R-FEAT-002 — Extrude regions with direction, start, taper and operation

**Requires:** R-FEAT-001, R-HIST-004

**Requirement.** One step can extrude several closed regions or flat faces. The distance goes to one side, to both sides equally (the typed value is the total), or to each side separately; or the shape ends at a picked face and follows it. It can start at an offset from the sketch. The sides can lean by −45° to +45° (assumed limits); a positive taper leans them in. The result makes a new body, joins, cuts, or keeps the overlap, with one body: the one named, else the body the sketch is drawn on, else the last body of the part (as built, #29; working on every body it touches is left for later). After a join, faces in one plane become one face. Errors are given when there is nothing to join or cut, when the taper closes the shape before its end ("the sides meet before 26 mm"), and when the end face is not met. Every distance takes a number with unit, an expression or a parameter; a minus on One side turns the direction round, so "−3/8 in" on a face cuts into it. The taper is a plain number of degrees.

**Rationale.** These options are those of the reference guide (SRC-18#p23). The tutorials use the offset start (carriage), the taper (case) and New body, Join and Cut.

**Verification.** Volumes and bounding boxes against hand calculations.

With a finished sketch selected, Extrude starts on it at once (C10): the regions that make material are picked, as an even-odd fill would show them, and the member can still click regions to add or take them out (#249).

---

### R-FEAT-003 — Push or pull a face and record it as a step

**Requires:** R-FEAT-002

**Requirement.** A face of a body can be pulled out or pushed in directly. Its neighbours follow: a sloped side keeps its slope. A round face changes its radius. Several faces can be moved at once by the same distance. Each action is a step with its own distance, which can become a parameter. The sketch and the step that made the face stay as they are; their later changes and the push add up. A push that goes through the body, or makes the face vanish, is refused.

**Rationale.** Members want to change a size where they see it, without going back to the sketch (SRC-15#p40, SRC-18#p8). Recording it as a step keeps the history honest.

**Verification.** Volumes for flat, sloped and round neighbours.

---

### R-FEAT-004 — Offer to take the matching regions too

**Requires:** R-FEAT-002

**Requirement.** When a region is picked for an extrude and the same sketch has others of exactly the same shape (also turned or mirrored, within 0.001 mm), a small card asks "Select the matching one too?", or names the number if there are more. Yes adds them all, No or simply going on leaves them out. The question comes once per pick. The added regions are remembered one by one, so they stay part of the step even if one is changed later.

**Rationale.** In the router table, both T-track slots need the same cut, and members forgot the second one (SRC-15#p25, SRC-20#p9).

**Verification.** A sketch with equal, mirrored and nearly equal regions.

---

### R-FEAT-005 — Revolve a profile

**Requires:** R-FEAT-002

**Requirement.** A closed profile is turned around a line by up to 360°. The line is a line of the profile's sketch, often a construction line, one of the sketch's two axes, or the X, Y or Z line of the origin when it lies in the plane of the profile; a straight edge of a body cannot be picked yet (as built, #30). While Revolve is open the origin's three lines are drawn in their colours through the whole model, and the sketch's x and y through its origin; once the profile is picked the one under the pointer lights, and a click takes it (as built, #254). An origin line out of the profile's plane is refused with the reason in the hint bar ("Z does not lie in the plane of Sketch 1. Click an axis in it"), and a click on nothing says what can be clicked. The profile may touch it, which gives a solid middle, but not cross it. New body, Join, Cut and Intersect work as for Extrude; Intersect with a square blank leaves a turned leg square where the profile is wider than the blank. If the sketch has exactly one construction line, it is taken as the axis.

**Rationale.** Legs, knobs and bushings need it (SRC-18#p23). The guided version for legs, with stations, is F-WOOD-5 and builds on this step.

**Verification.** Volumes by hand calculation.

---

### R-FEAT-006 — Sweep a profile along a path, also on a curved face

**Requires:** R-FEAT-002

**Requirement.** A closed profile is pushed along a path of connected lines, arcs or splines of a sketch; edges of a body cannot be picked as the path yet (as built, #30). It turns with the path or, with Keep upright, keeps its direction. Sharp corners of the path are mitred. With Follow face the path is laid like a sticker onto a flat face and the flat or round faces that join it smoothly, and the profile stays on the surface all the way round, as for the trim on the toaster. A round profile needs only a diameter. If the path bends too tightly for the profile, or leaves the face, the place is shown and nothing is built. New body, Join, Cut and Intersect work as for Extrude. As built (#30) Follow face is in the project file and the core; the Sweep panel does not offer it yet.

**Rationale.** A flat sketch cannot run round a corner, which is why the tutorial needs Follow face (SRC-24#p10, SRC-18#p33).

**Verification.** A tube by formula, the bead by distance measurements.

---

### R-FEAT-007 — Blend two or more profiles with a loft

**Requires:** R-FEAT-002

**Requirement.** A loft blends two or more closed profiles on different planes into one solid, in the order of the list. Each profile appears exactly in the result. HackCAD chooses matching points so that the shape does not twist; the member cannot move them yet (as built, #30). Optional guide curves shape the sides and must touch every profile. Two neighbouring profiles in one plane, a guide that misses, or a shape that crosses itself are refused. The list can be reordered from the keyboard (Alt+Up and Alt+Down). As built (#30) guide curves are in the project file and the core; the Loft panel does not offer them yet. New body, Join, Cut and Intersect work as for Extrude.

**Rationale.** Adapters and ergonomic shapes need it (SRC-18#p23).

**Verification.** End faces, closedness and volume limits.

---

### R-FEAT-008 — Compute previews fast against cached results

**Requires:** R-HIST-002

**Requirement.** While a tool is open, every change of a value asks the core for a preview. Only the step being set is evaluated, on top of the stored shape before it, and the answer is a coarse mesh (within 0.5% of the body's diagonal and 20° per facet; assumed). It arrives within 100 ms for a typical edit, defined here as a body with up to 200 faces. A newer request cancels an older one. Previews never touch the document or the undo list. After Enter, the step and everything after it are rebuilt at full quality.

**Rationale.** The 100 ms are a target of the design document (SRC-15#p57). Using the cached parents is what makes it possible (SRC-15#p45).

**Verification.** Benchmarks and a check of the document revision.

---

### R-FEAT-009 — Show a ghost while dragging or typing

**Requires:** R-FEAT-008, R-FEAT-002

**Requirement.** As soon as a tool has what it needs, a dashed translucent blue ghost shows the result. A cut shows the piece that will be removed. The ghost, the value beside the pointer and the field in the panel always agree, whether the member drags or types. Dragged values snap to a round step that depends on the zoom (0.1 to 5 mm, or 1/32 to 1/4 in; assumed), typed values are taken exactly, with units, expressions and names. Dragging an extrude into the body makes it a cut, and dragging out makes it a join again, unless the member chose the operation. A value that cannot be built turns the ghost red with one line of reason, and Enter does nothing until it works. Only Enter or OK commits. Esc leaves no trace, and a click into empty space does not commit.

**Rationale.** This is the app's central promise: see the result first (SRC-16#p1, SRC-16#p6).

**Verification.** One script is run against every tool in the toolbar.

---

### R-FEAT-010 — Fillet edges in groups

**Requires:** R-HIST-005, R-FEAT-009

**Requirement.** One fillet step holds groups A, B, C and so on, each with its edges and one radius. All groups are rounded together. A group can be "Same as" another group or use a parameter; a circle of groups is refused. A click on an edge takes all edges that continue it smoothly (within 0.1°; assumed), and this stays true after later changes: if the outline gets another corner, the new edge is rounded too. With Tangent chain off only the clicked edge is taken. "Inside corners" picks every inside edge of the body at once. An edge belongs to one group; its badge can be dragged to another. Removing a group leaves the letters of the others as they are.

**Rationale.** Grouped radii work the same way as in the sketch's Corners panel (SRC-15#p40). Edges are found again by their names (R-HIST-005), which is where fillets break in other tools.

**Verification.** Volumes, counts of rounded edges, and changes of earlier steps.

---

### R-FEAT-011 — Chamfer by distance, two distances or angle

**Requires:** R-FEAT-010

**Requirement.** A chamfer bevels edges in the same groups as a fillet. It is set by one equal distance, by two distances, or by a distance and an angle. Distances are measured along the faces from the edge; the angle is measured from the face that carries the distance and lies between 0° and 90°. Flip side exchanges the two faces, and along a chain the same side always comes first. Switching between Fillet and Chamfer keeps the picked edges and groups.

**Rationale.** Distance and angle set a slope that prints without supports directly (SRC-25#p10). A consistent side along a chain avoids a bevel that jumps from face to face.

**Verification.** Section area and slope.

---

### R-FEAT-012 — Blend corners smoothly

**Requires:** R-FEAT-010

**Requirement.** Where three or more rounds meet, for example two 12 mm rounds on top and an 8 mm vertical corner, the standard corner is pinched. Smooth blend fills it with one patch that joins every neighbour without a visible edge (within 0.5° and 0.001 mm; assumed). If a round cannot be built, the error names the edge or corner, the radius and the neighbouring size that limits it; the error coach turns that into "Too large for this edge · Try 1.5 mm". If only the blend fails, the standard corner is offered.

**Rationale.** The toaster's look depends on it (SRC-24#p6), and a pinched corner prints with a seam.

**Verification.** Angles along the borders of the patches.

---

### R-FEAT-013 — Hollow a body

**Requires:** R-HIST-005, R-FEAT-009

**Requirement.** Shell removes the picked faces and hollows the rest to an even wall, measured at right angles to each face, on the inside or the outside of the original surface. Without a picked face it makes a closed hollow space. If the wall is too thick, the thinnest place is marked and the largest wall that fits is offered. While the tool is open a section through the middle shows the wall and its size; closing the tool brings back the earlier view.

**Rationale.** A hollow body looks solid from outside, so the section opens by itself (SRC-24#p7).

**Verification.** Volume by hand and rays through the walls.

---

### R-FEAT-014 — Make a shell with two layers

**Requires:** R-FEAT-013

**Requirement.** With Layers set to 2, Shell makes an outer wall and an inner liner with a gap between them. Ribs join the two, spaced evenly under the closed end opposite the opening and as thick as the liner (position and thickness are assumed). With at least one rib the result is one body; with none it is two, named Outer and Liner. A cut can go "Through all layers", so that a slot lines up in both. If the three sizes together do not fit, the sum is named.

**Rationale.** In the toaster the outer layer carries the finish and the liner carries the motor clip and the lights, so clips do not show through (SRC-24#p7, SRC-24#p8).

**Verification.** Rays through the walls and a count of bodies.

---

### R-FEAT-015 — Add draft to faces

**Requires:** R-HIST-005, R-FEAT-009

**Requirement.** Draft leans the picked walls by an angle of up to 45° (assumed limit) against a pull direction. The direction comes from a picked flat face or plane, and the walls keep their size at that plane. The body gets smaller in the pull direction; a click on the arrow turns it round. Only the picked faces move, and they keep their names, so later steps still find them. Faces that cannot be tilted are named and shown in red.

**Rationale.** Castings and moulds need 1 to 3° to release (SRC-22#p10). The check for missing draft belongs to casting (F-MACH-5).

**Verification.** Slopes and sizes of a block.

---

### R-FEAT-016 — Make holes by screw or insert

**Requires:** R-HIST-005, R-FEAT-009

**Requirement.** A hole step has a type (Simple, Counterbore, Countersink, Tapped, Heat-set insert or Slot), a screw or insert, a depth, and one or more positions. The sizes come from the library entry of the screw or insert, each with its source; the step remembers "M3 socket head", not the numbers, so changing to M4 changes every size. A screw's size can be typed over; it is marked as the member's own and can go back to the standard. With Custom the member types all of them. A hole goes Through all material in its path or to a depth; the depth is measured where the hole has its full diameter (a tapped hole's depth is that of its thread, and it is drilled three pitches deeper), and a drilled hole ends in a 118° point, while the hole for an insert and a slot end flat. A countersink is just deep enough for the screw head to be level with the surface. Holes are placed by X and Y on a flat face (measured from the project's origin, as seen on that face), on sketch points, or centred on a round edge, and follow these. A slot has the width of the hole, and "±1.5" lets the screw move 1.5 mm to each side.

A blind hole that breaks through gets an amber warning; a hole that misses the part is red.

The tables hold M2 to M12, #4 to 1/2 in in UNC and UNF, M2 to M5 heat-set inserts and the 1/4-20 insert. R-MACH-004 and R-MACH-005 say where the sizes of the screws come from.

**Rationale.** Choosing the screw instead of looking up diameters removes a common mistake (SRC-18#p25).

**Verification.** Measures of a hole of each type.

---

### R-FEAT-017 — Show or model threads

**Requires:** R-FEAT-016

**Requirement.** A thread is normally only recorded and drawn as a texture: the model stays light, and drawings and CAM know that the hole is tapped. "Modelled" cuts the real 60° helix, for parts that are printed with their thread, and widens it by the printer's clearance, half on each flank. Modelled threads work for pitches of 0.4 to 4 mm and up to 20 turns (assumed limits). If the pitch is less than twice the nozzle width, HackCAD warns that the thread may not print and suggests a heat-set insert; the hole is still made, and the step shows the warning like any other. Both kinds are also available on round shafts.

**Rationale.** A modelled thread makes hundreds of faces and slows everything that follows, so it is a choice and not the default (SRC-15#p16, SRC-16#p24).

**Verification.** Solid checks and measurements on a section.

---

### R-FEAT-018 — Repeat steps or bodies in a line, a circle or along a path

**Requires:** R-HIST-004, R-FEAT-009

**Requirement.** Steps or whole bodies are repeated in one or two directions, around an axis, or along a path. The count includes the original and may be a parameter. A count of 1 leaves the original alone; a count of 0 leaves nothing, and the step stays in the history as "0 copies". Counts go up to 1,000 per direction and 10,000 in all (assumed). With "Fit evenly" the items are spread over a length with the same gap between them and at both ends. A full circle is divided equally; on a part circle the first and the last copy lie at its ends. Merge joins copies that touch into one body; those that do not touch stay separate, and the member is told. A single copy can be switched off by its dot. If some copies of a hole miss the body, the rest are still made and the number of misses is shown. Copies follow the original.

**Rationale.** Parameter-driven counts make one model serve every size (SRC-25#p6, SRC-25#p11). Zero dividers is a normal choice in a family of bins and must not be an error.

**Verification.** Counts, sizes and volumes.

---

### R-FEAT-019 — Mirror a step or body and keep it linked

**Requires:** R-HIST-004, R-FEAT-009

**Requirement.** Mirror makes a matching copy on the other side of a plane, a flat face or the middle plane of a body, such as a rail. The middle plane is taken from the body's size, so a longer rail moves the copy. The copy is an exact mirror image and nothing more: holes stay holes of the same size. It follows the original until the member switches Keep linked off; it then keeps its present shape and can no longer be linked again (assumed). The shape it keeps is read back once before the link is given up, so that no work is lost, and checked in full whenever the project is opened. Its description says "Makes a matching copy on the other side"; the card of its toolbar button says it in short, "Copy to the other side".

**Rationale.** Earlier drafts made Mirror change the part, which surprised members (UF-13 in SRC-18#p32). Left and right parts that drift apart are a common mistake when copies are not linked.

**Verification.** Positions and volumes after changes.

---

### R-FEAT-020 — Make an idler end from a mirrored motor mount

**Requires:** R-FEAT-019, R-FEAT-016

**Requirement.** "Make this an idler end" is offered on a mirrored copy of a motor mount. It fills the motor's bore and screw holes in the copy and cuts a slot for the idler's bolt, centred where the shaft was and in the direction of the belt, so that the belt can be tightened. The slot is 10 mm long and fits an M5 bolt (the bolt size and the measure between centres are assumed). It is a separate step: the original is untouched, and the copy still follows its other changes. If there is no motor mount, the action is grey with "Works on a copy of a motor mount".

**Rationale.** Keeping Mirror plain and naming the second action makes both predictable (SRC-27#p9).

**Verification.** Both ends are measured.

---

### R-FEAT-021 — Split a body with pins, dovetails or screw bosses

**Requires:** R-HIST-004, R-FEAT-009, R-FEAT-016

**Requirement.** Split cuts one or more bodies at a plane or flat face. Bodies that belong together, such as a skin and its liner, are cut in one action. The two halves can be joined by alignment pins, by dovetails, or by screw bosses, also combined. Every pin, dovetail and boss is made on both sides at once, with the sliding gap of the printer between them unless another is chosen. Pins are Ø4 × 5 mm with a small chamfer, placed far apart with at least 1.2 mm of material around the hole; dovetail sides slope by 15° (these sizes are assumed). Bosses take the sizes of the chosen screw, M2 by default. A pin without room is red and named. A plane that misses the body is refused. Everything stays editable: moving the plane or changing the number updates both halves.

**Rationale.** Large or hollow parts must be printed in pieces, and pins added by hand rarely line up on both sides after a change (SRC-15#p7, SRC-24#p12).

**Verification.** Volumes, gaps and counts.

---

### R-FEAT-022 — Make a two-part enclosure in one go

**Requires:** R-FEAT-013, R-FEAT-021

**Requirement.** Two-part enclosure asks for the wall, the split height and the lip clearance, and then runs Shell, Split and Lip for the member. The history shows the three steps inside one group; one undo removes it, and each step can be edited later. The hollow is closed until the split opens it. The lip sits on the inner half of the wall, so it cannot be seen from outside. Its thickness is half of what the wall leaves after the clearance, and its height equals the wall (both assumed). The groove is larger than the lip by the clearance, beside and above it. The lip is on the back shell unless the other half is chosen. A wall that is too thin for a printable lip is refused, and the smallest one that works is named.

**Rationale.** Most printed cases need exactly this sequence, and members who shelled after splitting got a closed inner wall (SRC-19#p15).

**Verification.** A section through the closed case.

---

### R-FEAT-023 — Size a hole from the part and a named fit

**Requires:** R-FEAT-016

**Requirement.** The member picks the part that goes in and how it should feel:

| Fit | Feel | Size of the opening |
|---|---|---|
| Clearance | drops in | part + `printer.clear` per side (0.25 mm) |
| Running | turns freely | part + `printer.run` per side (0.22 mm) |
| Slip | slides by hand | part + `printer.slip` per side (0.2 mm) |
| Press | is pressed in | diameter or width − `printer.press` (0.05 mm) |

The project stores "Press, 608 bearing" and not 21.95, so another bearing, another printer or a tuned gap changes the hole. Parts that are milled or cut use the gaps of the machine, and those of the material if the profile has them. Without a printer the built-in defaults above apply, and the panel says so. The panel always shows the part's size, the gap and the result.

**Rationale.** The right gap belongs to the printer and not to the model (SRC-15#p21, SRC-18#p26). The press value is a difference in diameter, as the tutorial's bearing shows: 22 becomes 21.95 (SRC-27#p15). `printer.run` is named by SRC-18#p26; its default is assumed and lies between Slip and Clearance, the order SRC-18 gives.

**Verification.** Measurements with two printer profiles.

---

### R-FEAT-024 — Cut a socket shaped like the part it holds

**Requires:** R-FEAT-023, R-FEAT-002

**Requirement.** With Socket, Extrude cuts a pocket that has the shape of another part, at the place where that part is. The member picks the part, the depth and the fit. The pocket follows the part's outer outline, larger on all sides by the fit; holes inside the outline, such as those of a hollow rail, are left out unless they are wanted. If the part is moved or exchanged, the pocket follows. Milled pockets get corners with at least the radius of the tool. A part that does not reach the face, or a pocket that leaves less than 0.4 mm of wall (assumed), is refused with the place.

**Rationale.** Tracing a V-slot rail by hand takes many dimensions and is wrong as soon as the rail changes (SRC-27#p7).

**Verification.** Distances between rail and pocket.

---

### R-FEAT-025 — Show the gap and test a fit before the long print

**Requires:** R-FEAT-023

**Requirement.** Choosing a fit opens an enlarged section of the gap with its size and scale, for example "0.25 mm · 40 : 1". Test fit makes a set of five small pieces for a quick print: the current gap and 0.05 and 0.10 mm less and more, each with its value engraved. For a round part they are rings 5 mm high with a 3 mm wall, otherwise low frames with the same opening (number, steps and sizes are assumed). The member clicks the one that fitted. That value is saved with the printer and its date, and every place in the project that uses the fit is updated: "6 places updated". If the printer is shared and may not be changed, the value is saved for this project only.

**Rationale.** A gap of a quarter of a millimetre cannot be seen on the model, and a failed eight-hour print is an expensive test (SRC-25#p7, SRC-27#p15).

**Verification.** Measurements of the pieces and the stored value.

---

### R-FEAT-026 — Run a profile around picked edges

**Requires:** R-FEAT-006, R-FEAT-010, R-FEAT-023

**Requirement.** The member picks a profile sketch and the edges, and the shape runs round them as a cut, a join or a new body. The profile's zero point lies on the edge; it can be turned upside down or to the other side, and moved away from the edge by an inset. Sharp corners are mitred; rounded ones are followed. With a fit, the whole profile moves by the gap. All steps that use the same sketch change with it, so a cell, its foot and the stacking lip always match. An open profile, or one that is too wide for a corner, is refused and the corner is shown.

**Rationale.** Roundovers, ogees, stacking lips and bases are one job: a shape along an edge. The separate sweep needs a plane and a path that members find hard to set up (SRC-15#p22, SRC-25#p5).

**Verification.** Sections through the sides and corners.

**As built (#47).** The step is `add_edge_profile` (IDs `edge_profile-1`, `edge_profile-2`, …) with the sketch, the picked edges, the operation, the fit, Upside down, Other side and the inset. The fit's gap comes from the named fits (R-FEAT-023): a cut grows by it, a lip or a foot shrinks by it. When the edges belong to another body that later steps change, as the cell cut after its foot, they are read as that body was at this step (C7). A corner that is too tight names the edge, as in "Profile too wide for this corner: Edge between Top face and Side 11".

---

### R-FEAT-027 — Put a drawing on a face at an exact size

**Requires:** R-FEAT-009

**Requirement.** An SVG or DXF file dropped on a face is placed in its middle at the size stored in the file; typing a width scales it evenly. It can then be dragged and turned. Curves stay exact. The report after the drop says how many outlines are closed and how many open, and Show leads to the ends of an open one. Gaps of up to 0.01 mm can be closed with one click. Open outlines are not raised or sunk. The drawing is stored in the project. A file without outlines, or one that is too large (over 50 MB or 100,000 curves; assumed), is refused with the reason. Scripts and links inside an SVG are ignored. An SVG without units is read at 96 units per inch, as the format defines (CSS Values 3, https://www.w3.org/TR/css-values-3/, checked 2026-12-27).

**As built (#80).** A drawing may go on any face with Text or Engrave, and an SVG or DXF file that is dropped on a face starts Engrave with it. The file is read on another thread, so the window stays usable. What is left out is named under the width. Text is counted (turn it into paths first). In SVG these are pictures, clip paths, masks, filters, patterns, markers and the gaps of dashed lines; in DXF hatches, points, dimensions, meshes, blocks that are not in the file and everything that stands at an angle to the drawing plane. `SOLID` and `TRACE` are read as filled shapes (#100). A shape that is fully transparent is not there. A white shape over a black one in an SVG is not a hole. A DXF file without units is read in millimetres, which is assumed. Compressed SVG and binary DXF files are refused. An outline that crosses itself is refused when it is raised or sunk, with the reason.

**As built (#445).** What a DXF file hides is not drawn and is named as hidden: things on layers that are off or frozen, things that are hidden by themselves, and things on a paper layout. Points that belong to dimensions and hidden attributes of blocks are not worth a word and are not named. In an SVG file `!important` has its priority, and a style sheet in another file is named, as HackCAD does not open it.

**As built (#381).** Every number of a curve is checked, also control points and weights, so a drawing that is accepted can always be read again from the project. The work for style sheets, attributes and parts that are used many times counts towards one limit. The limit of 200,000,000 letters is our own, from measurements on one Mac on 2026-12-30: files made to reach it are refused after at most 1.5 s of computing time, a 47 MB drawing with 24,000 shapes and 1,000 classes stays below it, and none of the 3,550 drawing files that come with Inkscape is refused for it. Rules of a style sheet beyond the first 20,000 are not used.

**Rationale.** Members bring artwork from Illustrator and Inkscape, and it usually arrives at the wrong size (SRC-26#p15). Shared files must not be able to run anything (SRC-15#p58).

**Verification.** Known drawings with checked sizes.

---

### R-FEAT-028 — Raise or engrave text and artwork

**Requires:** R-FEAT-027, R-FEAT-006

**Requirement.** Text, drawings and sketches can be raised from a face or sunk into it, by an amount measured at right angles to the surface. On cylinders and cones the artwork is wrapped without stretching; on other curved faces it is projected. Letters keep their holes, and overlapping letters become one shape. The text stays editable by double-click. The outlines are stored with it, so a project looks the same on a computer without that font, and the member is told that the font is missing. All faces of one text can be coloured together. Strokes thinner than the nozzle or bit get a warning, for example "Lines thinner than 0.4 mm may not print". A depth that would go through the part is refused unless it is meant to.

**As built (#80).** HackCAD comes with one font, Inter Bold; the fonts of the computer stand after it in the list. Letters are set one after the other: pairs are not moved closer together, and scripts that join or reorder letters are not set correctly. On a cylinder or cone the artwork goes round the surface; an artwork wider than the way round is refused. A warning about thin lines needs a chosen printer, or a width in Thinnest line. While a finished step is changed there is no preview in the view; OK shows the result. Many shapes that touch each other, run over the edge, lie on a curved face or go through the part are slower than shapes that stand alone.

**Rationale.** Labels and lettering finish a part (SRC-23#p12, SRC-24#p22). Fonts differ between the three systems, so the outlines must travel with the file.

**Verification.** Heights, depths and a missing font.

---

### R-FEAT-029 — Engrave scales and the router-table fence scale

**Requires:** R-FEAT-028

**Requirement.** A scale is made from a zero point, a direction, a length, a distance between ticks and one between numbers. Whole units have the longest ticks, halves shorter ones, the rest the shortest. Every tick is placed from zero, so small errors do not add up. The Fence scale preset for router tables is ready to use: the member clicks the bit opening and gets two rules from front to back, one at each end of the fence. They are 7 1/2 in long with a tick every 1/4 in, a number every inch and 0.02 in deep. Zero is the centre of the bit, and the numbers are upright for someone standing at the front. A rule from left to right can be added. The scales follow the opening when it is moved.

**As built (#80).** The distance between the two rules can be typed; 24 in, the length of a usual fence, is the most that is chosen by itself. The lines are 0.5 mm wide. The longest ticks are 0.4 of the distance between numbers, from 4 to 10 mm; the half ones three quarters and the rest half of that. Numbers are 2.5 to 5 mm high. These sizes are HackCAD's own, no published source was found. A scale without a zero point stands in the middle of the face. The place of a scale is typed in numbers, not as a formula. A scale has 2000 ticks at most.

**Rationale.** Members built this scale in the wrong direction, so that it showed nothing useful (UF-31 in SRC-18#p34, SRC-20#p12).

**Verification.** Positions of ticks and the reading direction.

---

### R-FEAT-030 — Join two bodies with snap fits

**Requires:** R-FEAT-023

**Requirement.** The member picks the body with the hook and the body with the catch; HackCAD places the hooks evenly along the shared edge and cuts matching catches. They can be dragged, and both sides always move together. When closed, the hook touches only its holding face; elsewhere there is the sliding gap of the printer. HackCAD chooses the hook's length so that the plastic bends by no more than 2% when it snaps (assumed for PLA, the most brittle common filament; the material's profile may say otherwise). If the body has no room for that length, the smaller overlap that would fit is named. Defaults are 2 hooks, 8 mm wide, 1.6 mm thick, with 0.8 mm overlap (assumed).

**Rationale.** Hooks that are too short break at the first use. The formula is the usual one for a straight cantilever and lets the tool give a sound length without asking for mechanics.

**Verification.** Overlap check, gap and strain.

**As built (#136).** The step is `snap_fit` (`add_snap_fit`, `edit_snap_fit`); hook width, thickness, overlap, clearance and strain are step values with the defaults above, the nozzle and slip fit come from the printer. Hooks are spread evenly along the shared edge; dragging them in the viewport is not built yet.

**In the panel.** Model > Print features adds each of the three as one Undo and fills the clearance from the printer profile with its source named (C6, C7); dragging hooks along the edge (SCR-MODEL-15 I2) is not built.

---

### R-FEAT-031 — Join two bodies with a living hinge

**Requires:** R-FEAT-009

**Requirement.** Two bodies that lie side by side are joined by a thin strip that bends. The member gives thickness and gap; the defaults are 0.5 mm and 2 mm (assumed). The strip is rounded into both bodies so that it does not tear at the root, and it lies flat on the bed side when the bodies share a bottom. A strip thinner than the nozzle width is refused: "Thinnest this printer can make is 0.4 mm". The gap must be at least 3.2 times the thickness (assumed, about half a circle around the strip) so that the hinge can fold shut. The result is one body. The panel notes that PETG, PP or TPU last longer here than PLA.

**Rationale.** The limits depend on the printer, and a hinge that cannot fold is noticed only after printing (SRC-18#p33).

**Verification.** Measurements and refusals.

**As built (#136).** The step is `living_hinge` (`add_living_hinge`, `edit_living_hinge`). Too small a gap fails with "The gap must be at least … mm for the hinge to fold shut."; too thin a strip with "Thinnest this printer can make is … mm."

**Refused.** The panel shows the refusal of C3 and C4 as a red ghost and does not add the hinge (C6).

---

### R-FEAT-032 — Print a zigzag spring in place

**Requires:** R-FEAT-009

**Requirement.** The member picks the part that moves and the part that stays, the number of turns and the travel. HackCAD builds a thin zigzag between them that is long enough not to close up at full travel, with the print-in-place gap (0.4 mm by default) to everything it does not touch. Lever, spring and wall become one body that prints in one go. The strip is two nozzle widths thick and the spring 10 mm wide by default (assumed). The preview shows it released and compressed. If there is not enough room, the missing length is named: "The spring needs 12 mm more room for this travel".

**Rationale.** No metal spring has to be bought or fitted (SRC-24#p9). How strongly it pushes depends on filament and print settings and is not calculated; the Test fit and a printed sample answer that.

**Verification.** Geometry checks on the released and the compressed spring, and one print.

**As built (#136).** The step is `spring` (`add_spring`, `edit_spring`); a travel must be given. The panel starts with 4 turns, as in TC-1, and 10 mm of travel: the documents give no defaults for these, so they are conservative choices of the build. The view `print_feature_sizes` gives the printer's nozzle, slip fit and print-in-place gap the panel suggests.

**Refused.** The panel shows the missing length of C5 as a red ghost and does not add the spring (C7).

---

### R-FEAT-033 — Close an opening with a light diffuser

**Requires:** R-FEAT-009

**Requirement.** A click on the edge of an opening makes a thin translucent body that fits into it. It follows the surface, is 1.2 mm thick and leaves a gap of 0.2 mm all round, so it can be pressed in with a drop of glue. It is a body of its own, named Diffuser, with a translucent material, so it can be printed in another filament. It changes with the opening. An open edge is refused with "Pick the edge of a closed opening".

**Rationale.** LEDs behind a bare window show as dots; a thin translucent layer spreads the light (SRC-24#p19).

**Verification.** Gap and thickness.

---

### R-FEAT-034 — Add a lip and groove to halves that are already split

**Requires:** R-FEAT-022

**Requirement.** Two bodies that meet on a plane get a lip and a matching groove afterwards. The shape follows the same rules as in the two-part enclosure: the lip is on the inner side of the wall, with the printer's gap. If the wall is uneven, the thinnest place decides. Where an opening such as a USB port crosses the seam, the lip stops on both sides of it. Bodies that do not meet on one plane are refused. The groove has the gap on both sides of the lip, since the walls of two separate bodies need not line up.

**Rationale.** Cases are often split first and refined later, also when they come from another tool (SRC-18#p33).

**Verification.** Comparison with the enclosure and a case with a port.

---

### R-FEAT-035 — Combine bodies in a part

**Requires:** R-HIST-004, R-FEAT-009

**Requirement.** A part can hold several bodies, each with its own name, material and visibility. Combine joins a body with others, cuts them from it, or keeps only what they share. The first body lends its name and material to the result. The others disappear unless "Keep the other bodies" is on, which is useful for cutting a part with a copy of its neighbour. Bodies that do not touch cannot be joined, and neither can those that touch only along an edge or in a point, because the result could not be printed or cut. A combination that leaves nothing is refused.

**Rationale.** Tools such as a gear generator make bodies that then belong to a larger part (SRC-27#p17).

**Verification.** Volumes and body counts.

## Revision history

| Version | Date | Change |
|---|---|---|
| 0.21.4 | 2026-12-30 | as built (#80): raised and engraved text and artwork; as built (#80): drawings on a face, and what a file leaves out; as built (#86): a screw's sizes can be typed over and are marked, a tapped hole is drilled deeper than its thread, and the tables reach M12 and 1/2 in; as built (#80): engraved scales and the distance between their rules |
| 0.21.0 | 2026-12-25 | as built (#322): tests for the template list of New sheet, the panel Undo of Print features, title_block, cutting_job and library_parts replace the coverage notes; as built (#137): the diffuser is built (E4 with the edge named by the click and Translucent white, S4 red ghost, I1 four kinds); the Lip tool offers Two bodies you click; the groove of a lip between two bodies has the gap on both sides (C5) |
| 0.20.18 | 2026-12-22 | as built (#320 audit): new definition criteria covered by clauses and test cases (F-APP-4 AC7 AC8, F-APP-5 AC8, F-LIB-1 AC8, F-XCH-4 AC3 AC6 AC7, F-ELEC-3 AC14 AC15, F-FEAT-12 AC6 AC7, F-DRW-1 AC7); A-API-1 lists the printer, library, cutting and circuit functions |
| 0.20.17 | 2026-12-22 | as built (#136): one Print features tool with a Make choice; snap fit gains Thickness and a shared Clearance row; hinge gap measured with a material note; spring gains Pressed and Show; Test fit opens the Fit tool; diffuser, S4 and dragging not built; snap strain is a step value; spring default turns and travel |
| 0.20.10 | 2026-12-21 | as built (#310): the refusal of C8 is guarded by tests; TC-4 verifies C8 and names them |
| 0.20.8 | 2026-12-21 | as built (#306): a shape kept as text in the project is read by HackCAD's own checked reader, never by the kernel's; a damaged one makes its step say so and the project opens |
| 0.19.15 | 2026-12-20 | as built (#47): Edge profile picks a sketch from a drop-down and tangent chains of edges; fits grow a cut and shrink a join; Turn row; red in the panel; edges of another body read at the step; no thumbnails or Sketch a new one |
| 0.19.13 | 2026-12-20 | as built (#45): Fit panel with a fit drop-down, the gap section in the panel, Test fit as OK and five gap buttons; the Part it holds field of Extrude makes a socket; held parts are bodies made before; milled corners get reliefs; test pieces in a part of their own with the gap on a tab; values saved to the project's printer |
| 0.19.11 | 2026-12-20 | as built (#41): the shell's section is drawn in the panel and the 3D view is left as it was (SCR-MODEL-07 E5, I2, R-FEAT-013 C4, TC-4); a closed hollow ghost needs a selected body (S1); the thinnest place and a face that cannot lean are outlined in red with the core's reason (S2, S3); ribs lie along the longest side (R-FEAT-014 C2) |
| 0.19.8 | 2026-12-19 | audit (#278): test cases backfilled for R-FEAT-002 C9, R-HIST-005 C14 C15, R-HIST-006 C11 (tests of #263); A-EVAL-1 as built (Step::after, left_by, preview thread start), A-API-1 hc_wait_rebuild in tests, R-VIEW-002 release attribution |
| 0.14.10 | 2026-12-18 | as built (#254): Revolve takes the X, Y or Z line of the origin in the profile's plane and the sketch's own x and y as its axis; they are drawn while Revolve is open, lit under the pointer and named in the panel, and a click that takes nothing says why in the hint bar |
| 0.14.9 | 2026-12-18 | as built (#249): a selected finished sketch counts as a sketch, which Sketch, Extrude, Revolve, Sweep, Loft and Measure use (R-TYPE-017 C7); Extrude starts on its material regions (R-FEAT-002 C10) |
| 0.14.5 | 2026-12-18 | as built (#43): the middle plane is a body's; Mirror's words are its description and card; the notices are quoted; TC-2 of R-FEAT-035 uses blocks; the tests are named |
| 0.14.4 | 2026-12-18 | as built (#40): badges beside the middle of each edge; Flip side per group; a size that fits is offered; Same as takes a group, a parameter is typed in the size; all picked edges turn red; the tests are named; R-FEAT-010 TC-3's last part is not met |
| 0.14.3 | 2026-12-18 | as built (#42): the fine-thread warning marks the step and the hole is still made; the tests are named; as built (#42): insert and slot holes end flat; X and Y are measured from the project's origin as seen on the face; refusals are C9 and TC-7; TC-5 names the M4 head of 7.5 mm; the tests are named |
| 0.12.4 | 2026-12-18 | as built (#30): Revolve turns about a line of its sketch or one of the sketch's axes, not an edge; Sweep follows curves of one sketch, not edges, and Follow face starts on a flat face; a loft's matches cannot be moved; the Revolve, Sweep and Loft panels as built (no angle arrow, Follow face or guide curves in the panel, Operation as a list, hints and the loft order line); pictures of the three tools |
| 0.10.35 | 2026-12-17 | as built (#29): extrude and push-pull work on one body; a minus on One side turns the direction round; =name makes a parameter in the field; a fraction with a unit is one number; the operation is a drop-down; Esc closes the properties over the view first |
| 0.3.3 | 2026-12-14 | as built (#4): the mesh tolerances are certain for round faces extruded square to the profile; more faulty input is refused; the seam of a round face is an edge |
| 0.2.0 | 2026-12-14 | Page created |
| 0.21.0 | 2026-12-25 | as built (#322): tests for the template list of New sheet, the panel Undo of Print features, title_block, cutting_job and library_parts replace the coverage notes; as built (#137): the diffuser is built (E4 with the edge named by the click and Translucent white, S4 red ghost, I1 four kinds); the Lip tool offers Two bodies you click; the groove of a lip between two bodies has the gap on both sides (C5) |
| 0.20.18 | 2026-12-22 | as built (#320 audit): new definition criteria covered by clauses and test cases (F-APP-4 AC7 AC8, F-APP-5 AC8, F-LIB-1 AC8, F-XCH-4 AC3 AC6 AC7, F-ELEC-3 AC14 AC15, F-FEAT-12 AC6 AC7, F-DRW-1 AC7); A-API-1 lists the printer, library, cutting and circuit functions |
| 0.20.17 | 2026-12-22 | as built (#136): one Print features tool with a Make choice; snap fit gains Thickness and a shared Clearance row; hinge gap measured with a material note; spring gains Pressed and Show; Test fit opens the Fit tool; diffuser, S4 and dragging not built; snap strain is a step value; spring default turns and travel |
| 0.20.10 | 2026-12-21 | as built (#310): the refusal of C8 is guarded by tests; TC-4 verifies C8 and names them |
| 0.20.8 | 2026-12-21 | as built (#306): a shape kept as text in the project is read by HackCAD's own checked reader, never by the kernel's; a damaged one makes its step say so and the project opens |
| 0.19.15 | 2026-12-20 | as built (#47): Edge profile picks a sketch from a drop-down and tangent chains of edges; fits grow a cut and shrink a join; Turn row; red in the panel; edges of another body read at the step; no thumbnails or Sketch a new one |
| 0.19.13 | 2026-12-20 | as built (#45): Fit panel with a fit drop-down, the gap section in the panel, Test fit as OK and five gap buttons; the Part it holds field of Extrude makes a socket; held parts are bodies made before; milled corners get reliefs; test pieces in a part of their own with the gap on a tab; values saved to the project's printer |
| 0.19.11 | 2026-12-20 | as built (#41): the shell's section is drawn in the panel and the 3D view is left as it was (SCR-MODEL-07 E5, I2, R-FEAT-013 C4, TC-4); a closed hollow ghost needs a selected body (S1); the thinnest place and a face that cannot lean are outlined in red with the core's reason (S2, S3); ribs lie along the longest side (R-FEAT-014 C2) |
| 0.19.8 | 2026-12-19 | audit (#278): test cases backfilled for R-FEAT-002 C9, R-HIST-005 C14 C15, R-HIST-006 C11 (tests of #263); A-EVAL-1 as built (Step::after, left_by, preview thread start), A-API-1 hc_wait_rebuild in tests, R-VIEW-002 release attribution |
| 0.14.10 | 2026-12-18 | as built (#254): Revolve takes the X, Y or Z line of the origin in the profile's plane and the sketch's own x and y as its axis; they are drawn while Revolve is open, lit under the pointer and named in the panel, and a click that takes nothing says why in the hint bar |
| 0.14.9 | 2026-12-18 | as built (#249): a selected finished sketch counts as a sketch, which Sketch, Extrude, Revolve, Sweep, Loft and Measure use (R-TYPE-017 C7); Extrude starts on its material regions (R-FEAT-002 C10) |
| 0.14.5 | 2026-12-18 | as built (#43): the middle plane is a body's; Mirror's words are its description and card; the notices are quoted; TC-2 of R-FEAT-035 uses blocks; the tests are named |
| 0.14.4 | 2026-12-18 | as built (#40): badges beside the middle of each edge; Flip side per group; a size that fits is offered; Same as takes a group, a parameter is typed in the size; all picked edges turn red; the tests are named; R-FEAT-010 TC-3's last part is not met |
| 0.14.3 | 2026-12-18 | as built (#42): the fine-thread warning marks the step and the hole is still made; the tests are named; as built (#42): insert and slot holes end flat; X and Y are measured from the project's origin as seen on the face; refusals are C9 and TC-7; TC-5 names the M4 head of 7.5 mm; the tests are named |
| 0.12.4 | 2026-12-18 | as built (#30): Revolve turns about a line of its sketch or one of the sketch's axes, not an edge; Sweep follows curves of one sketch, not edges, and Follow face starts on a flat face; a loft's matches cannot be moved; the Revolve, Sweep and Loft panels as built (no angle arrow, Follow face or guide curves in the panel, Operation as a list, hints and the loft order line); pictures of the three tools |
| 0.10.35 | 2026-12-17 | as built (#29): extrude and push-pull work on one body; a minus on One side turns the direction round; =name makes a parameter in the field; a fraction with a unit is one number; the operation is a drop-down; Esc closes the properties over the view first |
| 0.3.3 | 2026-12-14 | as built (#4): the mesh tolerances are certain for round faces extruded square to the profile; more faulty input is refused; the seam of a round face is an edge |
| 0.2.0 | 2026-12-14 | Page created |
