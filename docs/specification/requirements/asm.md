---
title: "Requirements: Assemblies"
spec_version: 0.21.4
status: draft
updated: 2026-12-30
page_id: REQ.ASM
---

# Requirements: Assemblies

### R-ASM-001 — Instances of one source

**Requirement.** A placed part is a reference to its source and a position. It holds no geometry of its own, so a change to the source appears at every place.

- The assembly solver must store an instance as a source reference (a part of the project, also one that came from the library, or a sub-assembly), a position and rotation, its insert mode and its name. Its size is that of the part: another size is another part, so that every mesh is there once. A board or a file of another project cannot be placed yet; an instance of one is kept and reported as missing.
- The assembly solver must show a change to the source in all of its instances after the next rebuild, with their positions unchanged.
- The assembly solver must not copy geometry into the document for an instance.
- The assembly solver must keep an instance whose source cannot be found, with its position and joints, and must report it as missing.
- The document store must make inserting, moving, renaming and deleting instances undoable, and must remove the joints of a deleted instance in the same step.

**Rationale.** "Instances hold only a transform and a source reference, keeping large assemblies light" (SRC-15#p45).

**Verification.** GoogleTest compares positions and geometry after an edit, and reads the saved file. Editing one side plate changes both plates of the gantry.

---

### R-ASM-002 — Sub-assemblies

**Requires:** R-ASM-001

**Requirement.** A named group of instances and joints behaves as one part where it is placed, and can be placed more than once.

- The assembly solver must create a sub-assembly from selected instances, or an empty one by name, keeping every part where it is in space.
- The assembly solver must keep joints between the members inside the sub-assembly, and must move a sub-assembly as one body in the assembly that holds it unless one of its own joints is marked as movable from outside.
- The assembly solver must allow sub-assemblies inside sub-assemblies, to a depth of at least 8.
- The assembly solver must refuse to place an assembly inside itself, directly or through others, naming the chain.
- The assembly solver must be able to dissolve a sub-assembly, keeping all parts in place and joining them as they were.
- The app window must let a sub-assembly be opened in place with the rest dimmed, and folded in the tree.

**Rationale.** The cast-frame machine is built this way (SRC-22#p16). The depth of 8 is assumed.

**Verification.** GoogleTest covers moving, nesting and loops; Qt Test covers opening in place. The gantry moves along the rails with one slider joint.

---

### R-ASM-003 — Large assemblies stay quick

**Requires:** R-ASM-002

**Requirement.** The same part drawn many times costs little more than once, far or folded parts are drawn in simplified form, and the app says when it is doing so.

- The viewport must draw all instances of the same source and size from one mesh in memory.
- The viewport must keep at least 30 frames a second on the minimum hardware while a 500-part assembly with 2 million triangles is turned, and 60 at 500,000 triangles.
- The assembly solver must respond to dragging one jointed part in that assembly within 33 ms a step.
- The viewport must draw folded sub-assemblies that are not being edited in simplified form, with their outer size kept within 1%, and must return to full detail when they are opened or selected.
- The viewport must use full detail for interference checks, exports and drawings, whatever is on the screen.
- The app window must say in the status block which groups are simplified.

**Rationale.** MX-5 asks for more than 500 parts at interactive speed, and SRC-15#p57 for 60 frames a second at 500,000 triangles. The values for 2 million triangles and for dragging are assumed.

**Verification.** Performance tests in CI with a generated assembly; GoogleTest shows that simplified shapes never reach a check or a file. A 500-part assembly can be turned, selected and dragged without noticeable delay.

---

### R-ASM-004 — Joint types and solving

**Requires:** R-ASM-001

**Requirement.** Six joints say how one part may move against another. The solver finds positions that satisfy all joints, or says which ones contradict each other and moves nothing.

- The assembly solver must offer these joints with these free movements: fixed, none; slider, along one line; revolute, around one axis; cylindrical, along and around one axis; planar, two directions in a plane and a turn in it; ball, all turns about a point.
- The assembly solver must satisfy every joint within 0.001 mm and 0.001 degrees.
- The assembly solver must find, for chains and closed loops, the solution nearest to the current position, and must not jump to a mirrored solution.
- The assembly solver must, when no solution exists, leave all parts where they are and name a set of joints that contradict each other of which none can be left out.
- The assembly solver must report joints that repeat what others already fix as "not needed", and must not treat them as an error when they agree.
- The assembly solver must refuse picks that cannot form the joint, and must say which geometry it needs. At least one of the two picks has to be a line, a flat face or a point that suits the type; the other may be a whole part. Two whole parts make only a fixed joint.
- The assembly solver must keep one part of the assembly, and one of every sub-assembly, still: the first one inserted, unless the member chooses another.

**Rationale.** The joints and their descriptions are from SRC-18#p27. Fixed is the name that members see; SRC-15#p17 calls it fastened. A silent jump to a mirrored solution is the most confusing failure of such solvers. The tolerances are assumed. Finding the smallest of all sets would mean trying every combination of joints; a set of which none can be left out says the same to a member, and is found by leaving out one joint after the other.

**Verification.** GoogleTest counts the free movements of each joint, solves closed loops, and tries random drags. Each joint allows exactly its own movements and no others.

---

### R-ASM-005 — Joint limits and dragging

**Requires:** R-ASM-004

**Requirement.** Limits are numbers, parameters or values that a library part brings with it. A dragged part stops exactly at its limits.

- The assembly solver must accept a lowest and a highest limit for every free movement as a value with a unit, an expression, or a value of one of the joined parts such as slide.travel.
- The assembly solver must stop a dragged part at its limits within 0.001 mm or 0.001 degrees, and must not let a part spring past a limit when the pointer moves fast.
- The assembly solver must follow a changed parameter, and must move a part that is now outside its limits to the nearest limit and say so.
- The assembly solver must refuse a lowest limit above the highest, and keep the earlier values.
- The assembly solver must copy type and limits to other selected parts of the same source through Same as first, with each part's own faces.
- The assembly solver must move only what the joints allow when a part is dragged, taking along the parts fixed to it.

**Rationale.** One parameter sets the rail, the belt and the limits (SRC-27#p3, SRC-27#p12). The slide part "carries its own travel" (SRC-23#p15).

**Verification.** GoogleTest drags to and past the limits; the tutorial's step is an acceptance test. The carriage stops at 0 and 500, and at 700 after travel becomes 700.

---

### R-ASM-006 — Joint suggestions, automatic fixed joints and Make it move

**Requires:** R-ASM-005

**Requirement.** A part dropped near something that fits is shown in place with one key to accept. Parts that simply touch are held together. From the Model workspace, Make it move leads straight to the joint.

- The assembly solver must look for matches between the connectors of a library part dropped on a placed part (shaft axes, hole patterns, faces) and the flat face under the pointer with the holes of which the rim is within 20 px of it.
- The assembly solver must order suggestions by the number of matching holes, then the matching shaft diameter, then the nearest face, and must add each suggestion turned by 90 degrees about its axis where the part allows it.
- The app window must preview the first suggestion, accept it with Enter, go to the next with Tab, and leave the part where it is with Escape.
- The assembly solver must cut missing holes into the host only on acceptance and only for a part inserted as a footprint or with its mount, never into a library part or a component of a circuit board, in the same undo step as the joint.
- The assembly solver must add a fixed joint marked "added automatically" between two parts in contact when neither has a joint to the other and one would otherwise be loose. It looks for them while Assembly is shown, and leaves out references, hidden parts, parts that share volume and parts whose automatic joint was deleted. It must remove the automatic joint when the member adds one of their own for the part that it holds, or moves that part.
- The app window must offer Make it move on every part in Model, place the part when it is not placed yet, and open Assembly with the Joint panel and the part already picked as the moving part.

**Rationale.** Members rarely place a part by numbers (SRC-16#p14), and look for joints in Model (UF-17). The distance of 20 px and the order are assumed. Only library parts have connectors, so a part drawn in the project gets no suggestions. Every suggestion is a fixed joint; its type can be changed afterwards.

**Verification.** GoogleTest for the order; Qt Test for keys and for Make it move. A NEMA 17 dropped on a bracket is seated with one key press.

---

### R-ASM-007 — An inserted mount is its own step

**Requires:** R-ASM-001

**Requirement.** When a part is inserted with its mount, what it cuts and adds to the host is listed in the history as one named step that belongs to the host part.

- The rebuild engine must add the mount as one step in the host's history, named after the part, such as "Motor mount", holding its holes and its added shapes.
- The rebuild engine must let the step be edited, turned off, reordered and deleted like any other, without removing the inserted part.
- The rebuild engine must move the mount with the part, as long as both stay on the same host.
- The rebuild engine must turn the mount off and say so when the part is deleted, and must offer to delete a mount whose part is gone.
- The rebuild engine must mark the step as failed with a reason, and leave the host unchanged, when the mount no longer fits it.

**Rationale.** "Part + mount hides what was cut into the body" (UF-77, SRC-24#p26).

**Verification.** GoogleTest measures the host's volume; Qt Test is not needed beyond the history panel's own tests. Turning Motor mount off closes the shaft hole and removes the clip while the motor stays.

---

### R-ASM-008 — Exploded view and build order

**Requires:** R-ASM-004

**Requirement.** A slider spreads the parts along the directions in which they are joined. It is a view only: no part or joint changes.

- The assembly solver must move each part along its joint's axis or face direction, in the reverse order of joining, so that at 100% no two parts' boxes overlap.
- The assembly solver must list the build order as numbered steps that follow the slider, and must let the member reorder them.
- The assembly solver must not change any position, joint or study, and must return every part exactly to its place at 0%.
- The app window must let Space play or reverse the explosion while the Explode panel is open, and only then.
- The assembly solver must keep a sub-assembly together as one step unless it is opened.

**Rationale.** The view shows the order in which the real parts go together (SRC-19#p22). Two sources use Space differently (SRC-18#p28 for Explode, SRC-16#p34 for repeating the last tool); it toggles Explode only while that panel is open.

**Verification.** GoogleTest checks positions; Qt Test checks the key. The handheld can be read from the exploded view as a sequence of steps.

---

### R-ASM-009 — Interference and tightest gap

**Requires:** R-ASM-005

**Requirement.** Every pair of bodies is compared. Overlaps are listed with their size, overlaps that a press fit intends are listed apart, and the tightest gap is given.

- The assembly solver must report each pair of bodies whose shared volume is more than 0.001 mm3, with both names and the volume, and must not report parts that only touch.
- The assembly solver must list an overlap that is meant apart, with what it is: a fit stored on a feature, as long as the overlap is no deeper than that fit, a screw in the thread of its hole, an insert or a pressed library part in its hole, and the screw of a pocket-hole joint.
- The assembly solver must report the smallest distance between bodies that do not touch, with both names.
- The assembly solver must include reference bodies, such as travel envelopes, unless the member turns them off.
- The assembly solver must be able to check the positions as shown, with all sliding joints at their highest limit, and with all at their lowest.
- The assembly solver must mark the result out of date when a part, a joint value or a fit changes, and must report a body that could not be checked instead of leaving it out.
- The assembly solver must let the member stop a check and go on working while it runs, and must check the handheld's nine bodies in under 2 s, and 500 parts in under 30 s in the background, on the minimum hardware.

**Rationale.** Fits by design are listed apart (SRC-18#p28); a screw is drawn at its full diameter and a thread is not cut into the hole, so without its own line every screw would look like a mistake. Open drawers and the mill's envelope are checked in SRC-23#p16. A silent omission would look like a pass. The volume limit and the times are assumed.

**Verification.** GoogleTest with exact solids; the tutorials' values as acceptance tests. The handheld gives 9 bodies, 0 overlaps and a tightest gap of 0.2 mm.

---

### R-ASM-010 — Bill of materials by process

**Requires:** R-ASM-002

**Requirement.** The list is worked out from the model whenever it is opened. It says what to print, cut, mill, cast and buy, and how many.

- The assembly solver must group parts under Print, Cut, Laser, CNC, Cast and Buy by their process, adding equal parts together across sub-assemblies.
- The assembly solver must leave out reference bodies and parts inserted in Reference mode, and must name the drawn parts that are not placed while others are, and the parts that have no shape, instead of leaving them out silently.
- The assembly solver must list cut length for stock parts, and the length to buy of an open belt with its spare.
- The drawing engine must print the list with the cut list on one Letter or A4 page for up to 35 rows at 9 pt or more, and must repeat the group's heading on further pages.
- The importer and exporter must write the same rows as CSV with a header row, and must write text that begins with =, +, - or @ so that a spreadsheet does not run it as a formula.
- The app window must filter the tree of the Assembly tab by one or more processes, show how many parts are shown out of how many, and leave the view and the selection unchanged.
- The assembly solver must count the placings of a part in one way for every list that gives a quantity, so that the parts list, the cut list, the lumber order, the sheet layout, the plan set, the print quantities and the export by process agree: each placing counts, mirrored and patterned copies and those in sub-assemblies included, and a copy inside a part counts times the placings of its part. While nothing is placed, each part counts once.

**Rationale.** The sources group by how parts are obtained (SRC-27#p24), and one list serves the whole project (SRC-19#p26). The number of rows is assumed. A body always has a process (R-FAB-001), so there is no group for parts without one. Cables and cable chains stand under Buy with the length to buy (R-ELEC-037). The tree of the Model tab has its own filter for one process (R-FAB-004). One count for all lists was added in #418: before, only this list followed the placings, and a member who placed a leg four times bought wood for one.

**Verification.** GoogleTest compares rows; a PDF test counts pages; Qt Test covers the filter. The camera slider's list shows the 600 mm rail under Cut, on one page.

---

### R-ASM-011 — Positioning constraints for parts

**Requires:** R-ASM-001

**Requirement.** Whole parts take the constraints that sketches have. They are solved by the solver of the joints, together with these, so a part can have a joint and constraints at the same time. A part that only constraints hold is one rigid shape on a plane.

- The assembly solver must offer centre on, concentric, distance, align (horizontal or vertical), equal spacing, symmetric, angle and lock position, between parts, or between a part and a face, edge or opening.
- The assembly solver must solve them together with the joints and links, with each part that no joint holds as a rigid body with two shifts and one turn on the chosen plane, within 0.001 mm and 0.001 degrees.
- The assembly solver must keep constraints when their target moves or changes size, and must move the part with it. The part that is picked first moves; the part that stays still never does.
- The assembly solver must refuse a constraint that contradicts others, must leave all parts in place when it refuses one, and must show the sketches' conflict card with the constraints and joints in words and what each choice removes.
- The assembly solver must mark a constraint whose target no longer exists, keep the part where it is, and offer to pick again.
- The assembly solver must accept values, units and parameters for distance, equal spacing and angle.
- The assembly solver must solve 50 parts with 100 constraints within 16 ms on the minimum hardware.

**Rationale.** One language for sketches and parts (SRC-28#p19). SRC-15#p46 proposed the sketch solver for it. As built the joint solver does it (#105): PlaneGCS works in one plane and knows no joints, so two solvers in turn could undo each other's work, and a contradiction between a joint and a constraint could not be named. Automatic layout and Place from case build on this later. The 50 parts and 100 constraints are assumed; the 16 ms is the sketch budget in SRC-15#p57.

**Verification.** GoogleTest covers each constraint with its counts of free movement, contradictions and random drags. A display centred on its opening follows the opening.

---

### R-ASM-012 — Placed, partly placed and free

**Requires:** R-ASM-011

**Requirement.** Every part shows whether it is held, partly held or free, and the totals are always in view. Dragging respects the state.

- The assembly solver must report each part as Placed with no free movement left, Free with all of them, and otherwise Partly placed with the list of directions that are free. The states are against the part that stays still. Of a group that hangs together but not on that part, one part is Free and takes the others along, and these are reported against it.
- The viewport must draw placed parts solid, partly placed parts with an arrow for each free direction, and free parts with a dashed outline and the tag "free".
- The app window must show the totals as "6 placed · 2 free", with "· 1 partly placed" when there are any, leave out a state that no part has, and update them after each change.
- The assembly solver must move a dragged part only in its free directions, and must not move a placed part.
- The core's interface must give the state and the free directions to other components, so that automatic layout can respect them.

**Rationale.** The states and their look are from SRC-28#p19. Colour must never be the only sign (SRC-16#p8).

The directions are counted at the place where a part stands. A part whose constraints prevent a movement only together, at just this place, is still reported as able to make it.

**Verification.** GoogleTest for states and dragging; Qt Test and a grayscale screenshot for the look. The three states can be told apart in a black-and-white screenshot.

## Revision history

| Version | Date | Change |
|---|---|---|
| 0.21.4 | 2026-12-30 | as built (#102): the sources are parts of the project and sub-assemblies, the size is that of the part; boards and files of other projects cannot be placed yet; as built (#103): own solver in space, a set of joints of which none can be left out, one still part per sub-assembly, suggestions for library parts only and as fixed joints, limits of the automatic joints, ends and values as the project keeps them; audit (#402): suggestions cover shafts, holes are cut for footprints and mounts, every suggestion is a fixed joint |
| 0.21.3 | 2026-12-27 | specification audit (#371): woodworking, fabrication, stock and architecture items as built; test cases backfilled; criteria linked to their clauses |
| 0.2.0 | 2026-12-14 | Page created |
| 0.21.3 | 2026-12-27 | specification audit (#371): woodworking, fabrication, stock and architecture items as built; test cases backfilled; criteria linked to their clauses |
| 0.2.0 | 2026-12-14 | Page created |
