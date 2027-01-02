---
title: "Requirements: CAM"
spec_version: 0.21.4
status: draft
updated: 2026-12-30
page_id: REQ.CAM
---

# Requirements: CAM

### R-CAM-001 — Job, setup and operation records

**Requirement.** A CNC job is stored in the project as plain data: a machine, a blank, a zero and an ordered list of setups, each with its operations. Toolpaths and simulations are worked out from it and are never the source of truth.

- The toolpath engine must store a job with a name, a machine profile reference (its ID and its name), the body that is cut, one stock, one work zero and at least one setup, and a setup with a side, a flip (none, X or Y), registration pins with their diameter, and an ordered list of operations.
- The toolpath engine must store each operation with its type, its geometry references, its tool, its depth, side, stepover, depth per pass, tabs, and the feeds and spindle speed that the user changed, and an on/off state.
- The document store must make every change to a job, a setup or an operation an undoable command.
- The project file must save and reopen a job with every field unchanged, and must not save toolpaths or simulation results as part of the document's intent, nor whether a machine is ready or a blank fits.
- The toolpath engine must keep a job whose machine profile cannot be found, mark it "machine missing", and refuse to simulate or post it.
- The app window must show the job's machine, blank size and fit in one line, and must keep tools that need a job unavailable, with the reason on hover and focus, until one exists.
- The toolpath engine must refuse to delete the last setup of a job.
- The toolpath engine must store with a job the material when a member chose one, and each bit that its operations use, once, with its number and a copy of its data, so that the job knows its bits without the library.

**Rationale.** Storing intent only, as for the rest of the document (SRC-15#p46), means old toolpaths can never be mistaken for current ones. Replacing a missing machine silently would apply the wrong travel and limits. The reference holds the name beside the ID, so that a member can read which machine is meant on a computer that does not have it. Fields and operation types that only a newer HackCAD knows are kept.

**Verification.** GoogleTest round-trips a two-setup job and undoes each kind of edit. A negative test opens a project whose machine profile has been removed. A job survives save, reopen and undo without a difference, and a missing machine never turns into another machine.

---

### R-CAM-002 — The blank and the machine's travel

**Requires:** R-CAM-001

**Requirement.** The blank is the part plus a margin, a stock-library item or another body. Its size is compared with the machine's travel before the job is created. This compares sizes only: HackCAD does not know where the blank sits on the machine.

- The toolpath engine must offer three kinds of stock: the part's bounding box plus a margin in X and Y, an item from the stock library, centred below the part, and a chosen body.
- The toolpath engine must default the margin to 12.7 mm (1/2 in) in projects that use inches and 10 mm in others, and must refuse a negative margin.
- The toolpath engine must refuse a blank that does not contain the part on every side, naming the side and the shortfall.
- The toolpath engine must refuse to create a job whose blank is larger than the machine's X or Y travel, giving both sizes, where a blank as large as the travel fits, and must not turn the blank by itself to make it fit.
- The toolpath engine must allow a job on a profile that has no travel yet, with the fit reported as unknown, never as fitting.
- The app window must keep Create job unavailable while the blank does not hold the part or does not fit the machine, with the reason beside the size.
- The viewport must draw the blank as a translucent outline around the part.

**Rationale.** The first crash a novice meets is a blank that does not fit. The margin defaults come from the router table tutorial (SRC-20#p18); the metric default is assumed.

A piece of stock is as thick as the library says. Plywood sold as 3/4 in is 23/32 in thick, so a part of 3/4 in does not fit into it and is refused with the shortfall. The Shapeoko's profile says 406 mm, so a blank of exactly 16 in (406.4 mm) is refused; the message then shows both sizes with enough places to tell them apart.

**Verification.** GoogleTest with the router table's numbers and with oversized, undersized and unknown cases; Qt Test for the dialog's states. The 20 × 14 in top gives a 21 × 15 in blank that fits, and an oversized blank cannot become a job.

---

### R-CAM-003 — Work zero, marker and explanations

**Requires:** R-CAM-002

**Requirement.** Zero is the point on the blank where the member touches off the bit. It is chosen from fixed places on the stock, drawn on the stock at all times, and explained in one sentence.

- The toolpath engine must let the zero be set to the top or the bottom of the stock at any of nine positions (four corners, four edge middles, the centre), or to a picked point on the surface of the stock, and must default to the top, front-left corner.
- The toolpath engine must express every coordinate of a setup relative to the job's zero as the blank lies in that setup, with X to the right, Y to the back and Z up.
- The viewport must draw the zero on the stock as three labelled axes that stay the same size on screen at any zoom.
- The app window must show the one-sentence explanations of Zero and Stock margin on hover and on keyboard focus.
- The toolpath engine must mark the job's simulation out of date when the zero changes.

**Rationale.** "Zero" and "stock margin" are new ideas for most woodworkers (SRC-20#p26, UF-26). A wrong zero is also the easiest way to cut in the wrong place.

A job has one zero. A place such as "top, front-left" is read on the blank as it lies in each setup, so after a flip it is again the corner in front on the left; a picked point stays where it is on the blank. The marker is dragged in the view or set in Job setup. A simulation carries the key of the job it was made from, and the check says "out of date" when that key has changed (#95).

**Verification.** GoogleTest checks coordinates against hand-worked values. Qt Test checks the marker and the explanations. Changing the zero from a corner to the centre moves every coordinate by half of the blank.

---

### R-CAM-004 — Machine profiles that ship with HackCAD

**Requires:** R-CAM-001

**Requirement.** HackCAD ships one CNC profile, the Shapeoko 3 XL; other machines are added with the setup wizard (R-CAM-029). A profile is either Ready or Not ready. Readiness is always worked out from its contents, so nobody can simply tick it. The Shapeoko is Ready.

- The profile store must hold, for each machine, its travel in X, Y and Z, the maximum feed in X/Y and in Z, the lowest and highest spindle speed, who starts the spindle (the G-code or the member by hand), the output units, the file mode, the way Z is measured again after a bit change, bitsetter, probe and tapping support, axis directions and scales, a dialect template, and where each value came from (measured, published or not set).
- The profile store must report a profile as Ready only when all travels, feeds and spindle speeds are finite and greater than zero, the lowest spindle speed is not above the highest, the units, the file mode and who starts the spindle are known, the template is valid, and no air-cut confirmation is outstanding.
- The profile store must report a profile whose file mode is one file per setup as Not ready while its template's bit-change block is empty.
- The profile store must work out readiness from the stored values every time it is asked, and must ignore any readiness flag found in a file.
- The profile store must ship "Shapeoko 3 XL" with travel 812 x 406 x 76 mm marked "published", one file per setup with a pause for each bit, Z touched off by hand at the pause, a spindle switched by hand, and no probe.
- The profile store must list by name every value that keeps a profile from being Ready.

**Rationale.** A guess here can drive a machine into its end stops. So a machine cannot be posted to until its travel and its bit-change commands are entered. The Genmitsu is left out until the space has written its controller (SRC-32). The mill stand tutorial shows a library mill with 11.8 x 7.1 in of travel (SRC-23#p16); that figure is an example, has no Z, and is deliberately not filled in. **The Shapeoko's travel** is the smaller of two published listings, because no source document gives a measured value: 32 × 16 × 3 in (812.8 × 406.4 × 76.2 mm) at [SparkFun](https://www.sparkfun.com/shapeoko-xl-z-plus-no-router-69mm.html), against 33 × 16 × 3 in at [Easel](https://easel.com/partners/machines/carbide3d-shapeoko-3) and a cutting area of 33 × 16 in on the maker's own page as it was in [January 2020](https://web.archive.org/web/20200108054859/https://carbide3d.com/shapeoko/) (all read 2026-12-28). **The highest feed**, 5000 mm/min on each axis, is the controller's setting in the [Shapeoko wiki](https://web.archive.org/web/20201111215629/https://wiki.shapeoko.com/index.php/Shapeoko_3) for a machine with a belt on Z; a Z axis with a screw may be slower. **The spindle speed**, 12,000 to 30,000 rpm, is that of the [Carbide Compact Router](https://shop.carbide3d.com/products/carbide-compact-router) (both read 2026-12-28); the machine is sold without a router, and another one has other speeds. **Assumed:** its hand-switched spindle and hand touch-off. **Open:** nobody has compared these values with the space's machine yet. Travel, feeds, router, Z axis, spindle switch and touch-off must be confirmed on it before the first cut (TC-M1).

A profile of the space or of the member takes the place of the shipped one with the same ID as a whole, not value by value, so that a measured machine never keeps a guessed value unseen.

**Verification.** GoogleTest reads the shipped profiles and takes required values away one at a time. A manual check compares the Shapeoko's profile with the real machine. On a fresh installation the Shapeoko is Ready, and a test profile without travel and bit-change commands is Not ready, with both named.

---

### R-CAM-005 — Tool library and the space's bits

**Requires:** R-CAM-001

**Requirement.** Bits are stored with the geometry that the checks need, and with the name and drawer that a member needs to find them. The space's own bits are kept apart from the built-in list.

- The profile store must hold for each tool: type (flat, ball, bull nose, V-bit, tapered ball, drill, countersink, surfacing, tap), flute style (upcut, downcut, compression, straight), diameter, tip angle or corner radius where the type has one, cutting length, reach below the holder, shank diameter, flutes, chip load, depth per pass and spindle speed per material, shop name, drawer, and whether the bit is there.
- The profile store must refuse a tool with a diameter, a cutting length or a flute count that is not greater than zero, a cutting length greater than the reach, or an included angle outside 10 to 170 degrees, naming the field.
- The profile store must keep inch and metric sizes as entered, and must convert sizes without rounding for calculation.
- The profile store must mark each tool as owned by the space or not, and must keep working from the last copy when the space library's folder cannot be reached.
- The profile store must bring a starter set of bits from the published data of their makers, each with the source and the day it was read for its sizes and for its speeds, and must not show any of them as a bit that the space has.
- The profile store must let a member save, change and remove a bit in the space's library or in the member's own, a bit of the member coming before one of the space and that before the starter set, and a bit of the starter set that is saved keeping its ID.
- The profile store must leave out, not fill in, a chip load, a depth per pass or a spindle speed that no source gives, and must say so where it is asked for.
- The app window must show owned tools first with their shop name and drawer, filtered by type and size.

**Rationale.** The collision checks are only as good as the bit's reach and cutting length, so impossible values must be refused at the source. Shop names let a member match the bit in the drawer (SRC-15#p55). Nobody has listed the bits of the space yet, so the starter set (#91) is only something to pick from: a bit counts as owned when a member adds it after looking in the drawer.

**Verification.** GoogleTest covers validation and the offline copy; Qt Test covers the list. A bit with impossible geometry cannot be saved, and the space's bits are found with the network drive unplugged.

---

### R-CAM-006 — Recommended bit with a reason

**Requires:** R-CAM-005

**Requirement.** Each operation gets one recommended bit and one sentence that says why. The choice follows fixed rules, so the same job always gets the same answer.

- The toolpath engine must only recommend a tool whose type suits the operation, whose diameter is no larger than the narrowest place it must enter, and whose reach is at least the depth of the cut.
- The toolpath engine must prefer tools owned by the space, and among those that qualify must take the largest diameter, then the tool already used in the job, then the lowest drawer name.
- The toolpath engine must recommend an upcut tool for a pocket and a compression or downcut tool for an outline in sheet goods, if one qualifies.
- The toolpath engine must recommend a 60 degree V-bit for engraved lines up to 0.6 mm wide if the space owns one.
- The toolpath engine must give each recommendation a reason of one sentence that names the limit that decided it.
- The toolpath engine must report "no suitable bit", with the size and type needed, when nothing qualifies, and must not recommend an unsuitable tool instead.
- The toolpath engine must take what a cut asks of its bit (the narrowest place, an inside corner, a hole, a screw head with its angle, or a line width) from the operation, where a member types it until the shapes of the model give it.

**Rationale.** The rules come from the picker described in SRC-15#p54 and the two recommendations in SRC-20#p19 and SRC-20#p20. Largest-first is the usual choice for stiffness and speed. The 0.6 mm limit is assumed.

**Verification.** GoogleTest with a fixed set of the space's bits, including bits that are one step too wide or too short. The T-track pocket gets the 1/4 in flat upcut from drawer B3, and the fence scale gets the 60 degree V-bit.

---

### R-CAM-007 — Feeds and speeds presets within the machine's limits

**Requires:** R-CAM-005, R-CAM-004

**Requirement.** Feeds follow from the bit, the material and the machine. Gentle, Normal and Fast change how hard the bit works. The numbers are always visible, can be edited, and never go past what the machine allows.

- The toolpath engine must work out the feed as spindle speed x flutes x chip load, with the chip load from the tool's entry for the material, multiplied by 0.7 for Gentle, 1.0 for Normal and 1.25 for Fast, and must default to Normal.
- The toolpath engine must limit the spindle speed to the machine's range first and then work out the feed from the limited speed.
- The toolpath engine must limit the feed to the machine's maximum, and must report that the value was limited.
- The toolpath engine must set the plunge feed to 30% of the feed, and no higher than the machine's maximum Z feed.
- The toolpath engine must not supply a feed when the tool has no chip load for the material, and must ask for the missing chip load.
- The toolpath engine must refuse an edited feed, plunge or spindle speed that is not a finite number greater than zero or that is above the machine's limit, and must keep the last valid value.
- The toolpath engine must work out the depth per pass from the tool's entry for the material, multiplied by 0.7 for Gentle and by 1.0 for Normal and Fast, so that no preset goes deeper than published, and the number of passes from it.
- The toolpath engine must not supply a depth per pass when the tool has none for the material.
- The app window must say beside the numbers where they come from and that nobody has cut with them yet, with the advice to start with Gentle on a piece of scrap.
- The app window must say by how many percent the feed lies above the one that the chip load of the bit gives at the same spindle speed, with that feed, and call it published only when a source is named for the numbers. When a limit of the machine holds the feed at or below it, it says nothing.
- The toolpath engine must take a circuit board as a material of its own, for which no bit of the starter set brings a number, and must not go by the stock of the project for a circuit board or a bought part.
- The app window must show the spindle speed, feed, plunge and chip load beside the preset, with their units.

**Rationale.** Plain words lead and the numbers stay on screen (UF-32, SRC-16#p32). The speed is limited before the feed so that a slow spindle does not push too much material past each flute. **Assumed:** the factors 0.7, 1.0 and 1.25 and the 30% plunge. The factors of the depth per pass are our own choice too: Fast moves faster, never deeper. The published values are the lowest that the cited makers give, and the limits of the Shapeoko 3 XL come from published pages: neither was tried on the machine. Since the published value is multiplied by 1.25, Fast goes beyond it, and the panel says so. The data of the bits keep only the low end of a published range, so the panel never claims that Fast is still within one.

**Verification.** GoogleTest with worked numbers; Qt Test for what is shown. The three presets give three feeds in the ratio 0.7 : 1 : 1.25 until a machine limit is reached.

---

### R-CAM-008 — Missing bit, its consequence and renumbering

**Requires:** R-CAM-006

**Requirement.** When the right bit is not in the drawers, HackCAD offers the nearest usable one and says what it will do to the part. It never swaps a bit without asking.

- The toolpath engine must mark an operation "needs a bit" when no suitable bit is owned, and must keep that state until the member accepts a substitute or adds a bit.
- The toolpath engine must offer as substitutes only tools that can make the cut without removing material outside the shape allowed by the hole or pocket, and must mark the one with the smallest effect as the safe choice.
- The toolpath engine must state the effect of each substitute in one sentence with a number, taken from the substitution table for countersinks: a 90 degree bit for an 82 degree #10 flat head leaves the head about 0.01 in proud when the diameter of the screw hole is given, and 0.03 in is said when it is not.
- The toolpath engine must not change a tool without the member's action.
- The toolpath engine must renumber the job's tools on request, in the order of first use from T1 without gaps, and must update every operation, the setup sheet and the files that are posted afterwards.
- The toolpath engine must mark the simulation out of date after a substitution, and the posted files out of date after renumbering.

**Rationale.** Members cannot judge a substitution by themselves (UF-33), and tool numbers that jump from T4 to T6 invite fitting the wrong bit (UF-37, SRC-20#p28). Silent swaps would hide the effect on the part.

**Verification.** GoogleTest covers the rules and the renumbering; Qt Test covers the card. The countersink operation warns, the 90 degree V-bit clears the warning, and renumbering closes the gap.

---

### R-CAM-009 — Operations made from the model's features

**Requires:** R-CAM-001, R-CAM-006

**Requirement.** Pockets, holes, text and the outline already on the model become operations when the job is created. They stay linked to the model, and run in a safe order.

- The toolpath engine must create one operation for each machining feature that can be reached from the setup's side, taking the shape, the depth and the side from the feature.
- The toolpath engine must order new operations as pin holes, facing, pockets, openings, holes, countersinks, engraving and the outline, with the outline always last in the job; while the only setup leaves shapes for the other side, the outline waits for that side.
- The toolpath engine must refuse a manual order that puts the outline before another operation of the same side, or anything before the pin holes.
- The toolpath engine must list the features that can only be reached from the other side, and must not create an operation that cuts through the part to reach them.
- The toolpath engine must follow a changed feature, and must mark an operation as a problem, keeping its settings, when its feature has been deleted.
- The toolpath engine must limit the depth to the stock's thickness, and must end a through cut 0.5 mm below the stock.
- The viewport must draw cutting moves as solid lines and moves above the stock as dotted lines, with only the selected operation at full strength, or all of them while no operation is selected.

**Rationale.** This is the step that "removes the hardest CAM setup work" (SRC-20#p28). An outline cut too early releases the part while it is still being cut. The 0.5 mm overcut is assumed.

**As built (#92).** One step of the history gives one operation, so a pattern of slots is one pocket. Holes, countersinks and engraving get their operation and wait for their toolpath (#93). No facing is proposed: the model does not say that a blank is uneven.

**Verification.** GoogleTest uses the router table model and edits it. The router table top gives five operations for setup A without any entry by the member.

---

### R-CAM-010 — Pocket toolpaths

**Requires:** R-CAM-009

**Requirement.** A pocket is cleared in layers from the inside out, with a gentle way in. The bit never passes outside the pocket's wall. Corners and slots it cannot enter are reported, not skipped in silence.

- The toolpath engine must keep the tool inside the pocket's boundary, with no more than 0.02 mm of cut outside it.
- The toolpath engine must clear the pocket's area with a stepover of 40% of the tool's diameter by default, accepting 5% to 90%.
- The toolpath engine must cut in layers no deeper than the depth per pass, which is the published one of the tool for the material or the one that the member typed (R-CAM-007), and which can never exceed the tool's cutting length; without either it asks for one and makes no path.
- The toolpath engine must enter each layer by a ramp or a helix of at most 3 degrees, and must only plunge straight down with a tool marked as centre-cutting and only where a ramp does not fit.
- The toolpath engine must leave islands standing and end on the pocket's exact depth and wall, within 0.02 mm.
- The toolpath engine must report material that the tool cannot reach, with the place and the narrowest width, and must report "no safe path" when the tool does not fit at all.

**Rationale.** The offsets are worked out in the program itself, from the lines and arcs of the pocket's edge: every way round is measured from the edge and not from the way before it, so that small errors do not add up, and arcs stay arcs. Clipper2, which was planned for this (SRC-15#p43), works on polygons, so that arcs would have become short straight pieces, and would have been one more library to carry. A depth per pass of half a diameter was assumed first; it would have stood beside the published numbers of R-CAM-007 as a second answer. A straight plunge with a bit that cannot cut at its centre burns or breaks it. **Assumed:** 40%, 3 degrees, and the 0.02 mm tolerance.

**Verification.** GoogleTest sweeps the tool along the path and compares the cut with the pocket, on rectangles, islands and slots that are too narrow. A measured pocket has the right depth and walls, and the bit's path never leaves it.

---

### R-CAM-011 — Outline cuts with holding tabs

**Requires:** R-CAM-010

**Requirement.** An outline cut releases the part, so tabs keep it attached to the blank until the member cuts them by hand.

- The toolpath engine must cut outside the line for an outer outline and inside for an opening, offset by the tool's radius, with no more than 0.02 mm cut into the part.
- The toolpath engine must add tabs by default to every through cut that would release a piece: four tabs, 6 mm wide and 2 mm high, spaced evenly and kept out of corners; at most half of the stock's thickness high, and fewer where four do not find room.
- The toolpath engine must lift the tool over each tab so that its full width and height remain, measured after the tool's radius has been taken into account.
- The toolpath engine must warn when tabs are turned off on a cut that releases a piece, and must keep the warning on the operation and on the setup sheet.
- The toolpath engine must refuse tabs higher than the stock or so wide that they touch each other.
- The toolpath engine must lead in and out of the cut along a ramp of at most 3 degrees that stays outside the part.

**Rationale.** A part that comes loose can be thrown by the bit. The four 6 x 2 mm tabs are assumed for sheet goods up to 19 mm.

**As built (#92).** The warning about missing tabs stands on the operation. The setup sheet is not built yet; it takes the warning from the same data.

**Verification.** GoogleTest measures the remaining stock after the cut. After the outline the part is joined to the blank by four tabs of the stated size.

---

### R-CAM-012 — Toolpaths keep up with the model

**Requires:** R-CAM-010

**Requirement.** After an edit only the affected toolpaths are made again, in the background. The earlier simulation stops counting at once, before the new paths are ready.

- The toolpath engine must make the affected 2.5D toolpaths again within 2 s of an edit, for the router table job on the minimum hardware.
- The toolpath engine must make again only operations whose inputs changed.
- The toolpath engine must cancel a calculation when a newer edit arrives, and must not publish a result from a cancelled calculation.
- The toolpath engine must mark the job's simulation and its posted files out of date at the moment that the edit is committed.
- The toolpath engine must mark an operation whose path could not be made as a problem, and must not keep showing or posting its earlier path.

**Rationale.** Stale toolpaths that look valid are dangerous. The 2 s budget is from SRC-15#p56.

**Verification.** GoogleTest with a fake clock and slow calculations; a performance test in CI on the router table job. No sequence of edits leaves an old path that looks current.

---

### R-CAM-013 — Hole operations from the hole's type

**Requires:** R-CAM-009

**Requirement.** A hole carries its thread, fit or countersink. Those decide which operations it gets, and their sizes come from the model.

- The toolpath engine must create these sequences: plain hole, spot and drill; tapped hole, spot, tap drill and tap; countersunk hole, drill and countersink; counterbored hole, drill and counterbore pocket; hole with a fit or with a tolerance narrower than 0.1 mm, drill undersize and helical bore.
- The toolpath engine must group holes of the same type and size into one operation per step.
- The toolpath engine must withdraw the drill to 2 mm above the stock after every peck of at most three diameters when the hole is deeper than three diameters.
- The toolpath engine must aim a fitted bore at the middle of its limits and finish with a spring pass of 0.1 mm.
- The toolpath engine must tap at a feed equal to the pitch x spindle speed, and must refuse to tap on a machine whose profile does not declare tapping support.
- The toolpath engine must refuse a drill whose diameter differs from the hole by more than 0.05 mm unless the member accepts it, and must state the difference in size; until then the operation has no path.
- The toolpath engine must cut a hole with a flat bit along a helix when no drill of its size is owned and the flat bit is smaller than the hole.
- The toolpath engine must end a hole that goes through 0.5 mm below the blank unless the member types another amount, must say how far the bit goes below the work, and must not take a bit deeper than its cutting length, measured from the top of the blank.
- The toolpath engine must refuse to tap when no operation before it opens the hole, when the pitch of the tap is not the pitch of the thread, or when nobody published or typed a spindle speed for it.

**Rationale.** "You choose tools and passes; the sizes come from the model" (SRC-22#p15). Tapping with the wrong feed, or on a spindle that cannot keep time, breaks the tap in the work. A hole deeper than about three diameters is commonly drilled in pecks, each of no more than five diameters (Wikipedia, "Drilling", checked 2026-12-30); three is the more careful number. **Assumed:** the 2 mm withdrawal, the 0.05 mm tolerance, the spring pass, the 0.5 mm below the blank, and tapping support as a profile field that is off in both shipped profiles.

**Verification.** GoogleTest with the side plate's holes, with machines that cannot tap, and with random holes, bits and depths. The side plate's hole group turns into spot, drill and Tap M5, and its bore measures within Ø22 H7.

---

### R-CAM-014 — Countersink, engrave and V-carve

**Requires:** R-CAM-009

**Requirement.** Pointed bits cut wider as they go deeper, so the depth is worked out from the width that the model asks for.

- The toolpath engine must set a countersink's depth so that its diameter at the surface matches the hole's countersink diameter within 0.05 mm, for the angle of the bit that is used, and must say by how much a screw head stands out when that angle is not the one of the countersink.
- The toolpath engine must engrave a line along its centre at the depth that gives the line's width, taking the bit's angle and tip width into account.
- The toolpath engine must V-carve closed shapes by varying the depth so that the bit touches both edges, down to the floor that the model gives the shape or to a shallower depth that the member typed, and must not cut outside the shape by more than 0.02 mm, except along an engraved line that is reported as wider.
- The toolpath engine must limit every V-cut to the bit's cutting length and to the stock's thickness less 1 mm, must flatten the floor at that depth, and must report where a floor was flattened.
- The toolpath engine must report engraved lines narrower than the bit's tip as "will be wider than drawn", with both widths; in a V-carve it must leave such a place uncut and report it with its width.
- The toolpath engine must refuse a shape that does not begin at the top of the part with upright sides or that runs out over the side of the part, and a bit whose angle nobody typed.

**Rationale.** Fine lines need a pointed bit; a flat one would leave blunt grooves (SRC-20#p20). Without a depth limit, a wide letter could be cut straight through the board. A shape that is open at the side has no second edge there, so a pointed bit would cut wider than drawn.

**Verification.** GoogleTest with trigonometric reference values and with random shapes and bits. A 60 degree bit engraves the fence scale's 0.02 in lines at 0.44 mm deep.

---

### R-CAM-015 — Facing

**Requires:** R-CAM-009

**Requirement.** Facing flattens a blank or removes the allowance from a casting. Passes follow the blank's real shape.

- The toolpath engine must cover the whole chosen face with passes that overlap by at least 10% of the tool's diameter and run past its edges by half of the diameter, unless a neighbouring wall is in the way.
- The toolpath engine must remove exactly the allowance, in the number of passes or the depth per pass that the member chose, must not take a bit deeper than its cutting length and must warn when a pass is deeper than the bit is known to take.
- The toolpath engine must keep the tool out of neighbouring walls and report the strip that it could not face; the tool stays 0.5 mm off a wall.
- The toolpath engine must approach the first cut from outside the stock, and must make no path when the tool cannot get to all of the face from there.

**Rationale.** The casting tutorial faces 2 mm in two passes (SRC-22#p14, SRC-22#p15). Running past the edge avoids a ridge. The overlap and the 0.5 mm are assumed. The app does not know where clamps are, so a path can run through one until they can be described. A face is not proposed from the model: only the member knows whether the top of the blank is rough.

**Verification.** GoogleTest with a flat blank, with a face that is beside a wall and with random faces, walls and bits. The casting's 2 mm allowance is gone after two passes of 1 mm, and no strip is left.

---

### R-CAM-016 — Operation names explain themselves

**Requires:** R-CAM-009

**Requirement.** Every operation has a plain name and one sentence that says what it does.

- The app window must hold one sentence of at most 90 characters for each of: Face, Pocket, Contour, Drill, Peck drill, Spot, Bore, Tap, Countersink, Engrave, V-carve, Relief rough, Relief finish, Pin holes, Isolation and Outline.
- The app window must show that sentence under the name in the operation panel and, on hover or keyboard focus, in the toolbar for every type that has a tool there.
- The app window must keep the sentences in the translatable strings, and must have one for every operation type.

**Rationale.** Bore, tap and helical are machining terms (UF-45, SRC-22#p22). The length limit is assumed, to fit one line. The sentences stand beside the names of the operations, so that both change together. Peck drill has no tool in the toolbar, because Drill comes up by itself where a hole is deep.

**Verification.** Qt Test goes through the operation types of the interface description and reads the panel and the toolbar. A member can read what Bore means without leaving the panel.

---

### R-CAM-017 — Flipped setup on registration pins

**Requires:** R-CAM-009, R-CAM-003

**Requirement.** Two pins in the margin put the blank back in the same place after it is turned over. The pins must lie on the flip axis, because only points on that line stay where they are.

- The toolpath engine must turn the blank by 180 degrees about the stock's centre line parallel to X or to Y, so that a flip on X takes (x, y, z) to (x, -y, -z) measured from the stock's centre.
- The toolpath engine must place two pins on the flip axis, one in each margin, with a default diameter of 6.35 mm, and with at least 3 mm of material between a hole and both the stock's edge and the part.
- The toolpath engine must refuse to place pins when the margin is narrower than the pin's diameter plus 6 mm, giving the margin that is needed.
- The toolpath engine must make drilling the pin holes the first operation of the first setup, through the stock and 6 mm into the spoilboard.
- The toolpath engine must work out where each pin hole lies after the flip and report an error naming the pin and the distance when it misses its hole by more than 0.05 mm.
- The toolpath engine must treat a failed pin check as a reason that blocks posting; a turned setup after the first that has no two pins must count as failed.
- The toolpath engine must move the outline cut to the last setup and cut it last there when it places pins.
- The toolpath engine must not give a path to a cut that comes closer than 1 mm to a pin, must name the pin, and for an outline must name the margin that the bit needs.
- The toolpath engine must refuse a typed pin hole that leaves less than 3 mm to the edge of the blank or to the side of the part; it must take a pin that stands in the part and say that its hole stays there.
- The toolpath engine must give all pins of a job one diameter, and must say how long a pin may be: 6 mm in the spoilboard and half the thickness of the blank.

**Rationale.** The flip axis and the pins are easy to get wrong (UF-27, SRC-20#p26), and an error ruins the second side. The 3 mm wall, the 6 mm depth in the spoilboard, the 0.05 mm tolerance, the 1 mm between a bit and a pin and the longest pin are assumed. As built (#94), the margin of the third clause has room for the pin but not always for the bit of the outline beside it: a 1/4 in pin and a 1/4 in bit take 0.658 in, so that the router table's 1/2 in margin holds the pins and its outline gets no path until the margin is wider or the bit narrower. Two pins that lie evenly about the middle also fit when the blank is turned about the other axis; the marked front edge and the sentence of R-CAM-018 are what guards against that.

**Verification.** GoogleTest works through the router table's numbers, moves a pin off the axis, and checks random blanks, parts, zeros, turns and pins with a separate calculation. The router table's pins are at (0.25, 7.5) and (20.75, 7.5) in, and land on themselves after the flip.

---

### R-CAM-018 — Flip animation and flip wording

**Requires:** R-CAM-017

**Requirement.** The member sees the blank turn over, reads in words which edge goes where, and finds the same words on the printed sheet.

- The viewport must show the blank turning about the chosen axis in 1 to 2 s with its front edge marked, and for a turn on Y its left edge as well, and must repeat the animation on request.
- The app window must show three still pictures instead when the system asks for reduced motion.
- The toolpath engine must produce the flip's sentence from the axis: X, "Turn the blank over so that the front edge goes to the back."; Y, "Turn the blank over so that the left edge goes to the right."
- The app window must show the same sentence in the panel and on the setup sheet, and the result of the pin check beside it.
- The toolpath engine must produce a sentence of the same kind for a blank that is turned half round on the table, for one that stays as it lies, and for a first setup that cuts the underside.

**Rationale.** As built (#94), Replay is in the panel, the part stays where it is and is drawn faint while the blank turns over it, and the setup sheet is a preview on the screen, marked NOT READY TO RUN; it is printed with the rest of the sheet (R-CAM-023 and later). A two-sided job most often fails at the machine because the blank was turned the wrong way (SRC-20#p26). One sentence from one source cannot contradict itself.

**Verification.** Qt Test reads the sentences and compares the animation's last picture with setup B. The words, the animation and the second setup's coordinates describe the same turn.

---

### R-CAM-019 — Export a side with layers by depth

**Requires:** R-CAM-017

**Requirement.** Members who use other CAM software can take each side as a drawing whose layers say how deep to cut.

- The importer and exporter must write one DXF or SVG file per setup, with the outlines as that side is seen from above and the setup's zero as the origin.
- The importer and exporter must put outlines of different operations or depths on different layers named operation-depth-unit, such as POCKET-9.525MM, and through cuts on OUTLINE-THROUGH, or for a hole on its own such as DRILL-THROUGH; the depth counts from the top of the blank as it lies in that setup and is always given in mm.
- The importer and exporter must write finished outlines, not toolpaths, and the pin holes on a layer of their own named PINS.
- The importer and exporter must refuse to write an outline that is open by more than 0.001 mm, and must name the operation.
- The importer and exporter must name every operation that a drawing cannot show, such as a relief, and must refuse a side that cuts nothing.

**Rationale.** Per-side export with depth layers is a Must (MX-3, SRC-15#p20). The closing tolerance is the export pipeline's (SRC-15#p52). As built (#94), a face operation is drawn as the edge of the blank, and a drawing shows the shape that is asked for, also where a round bit cannot reach a corner.

**Verification.** GoogleTest reads the files back with a separate reader. Both files of the router table, opened in another program, line up on the pin holes.

---

### R-CAM-020 — Simulation finds what could go wrong

**Requires:** R-CAM-012, R-CAM-004

**Requirement.** The simulation runs every move of every setup against the real blank, the finished part, the bit with its holder, the workholding and the machine's travel. It reports six kinds of problem, and only a complete run with no findings counts as a pass.

- The simulation must report a gouge where the tool cuts more than 0.1 mm into the finished part.
- The simulation must report a gouge where a cut goes more than 0.1 mm deeper into the board under the blank than its operation is meant to: 6 mm for the holes of registration pins.
- The simulation must report contact, or a distance of less than 1 mm, between the moving tool or holder and a registration pin, and must count the pin as standing in the lower half of the blank.
- The simulation must report uncut stock where more than 0.1 mm is left in a place that an operation was to clear, and must list what the shape of the chosen bit leaves (the rounding in inside corners, and the round ends and the ridges of engraved lines) as a note, not as a finding.
- The simulation must report every rapid move during which any part of the tool or the holder touches stock that is still there at that moment.
- The simulation must report a tool that is too short when the cut is deeper than its cutting length, or when its shank or holder touches the stock or the part.
- The simulation must report contact, or a distance of less than 2 mm, between the moving tool or holder and the workholding.
- The simulation must report travel exceeded when the distance between the highest and lowest coordinate in X, Y or Z, counting the retracted moves and the zero point itself (where the bit is touched off), is greater than the machine's travel.
- The simulation must give each finding its kind, its setup, its operation, its move, its place and its size.
- The simulation must check every move with a cell size of 0.1 mm or less, whatever the playback speed is, and must give the same findings with and without a GPU.
- The simulation must store with its result a fingerprint of every input (stock, part, workholding, zero, setups, operations, tools, feeds, toolpaths and machine profile), and must report "not simulated" if the run was cancelled, failed or ran out of memory.
- The simulation must name with every result what it does not know or did not check, such as an axis whose travel the machine profile does not give.
- The app window must move the scrubber, the view and the selected operation to a finding when it is clicked.

**Rationale.** This check decides whether G-code may be written, so it runs in the core at a fixed precision and does not depend on what the screen can draw. A cancelled or partial run must never look like a pass. The six kinds are from SRC-15#p54; **assumed:** the 0.1 mm limits and the 2 mm distance from clamps. The travel check compares sizes only, because HackCAD does not know where zero lies on the machine.

**As built.** The simulation runs in the core on the processor alone, on a field of heights with cells of 0.1 mm, and starts from the blank that the earlier setups leave. A click on a point, a drill or a bit with a slope is taken with its real shape. When the memory for the cells would pass 3 GiB the run fails as "not simulated". Values that nobody published are **assumed**, and the result names them: a holder 35 mm wide, 400 mm/s² where the machine profile gives no acceleration, and 118° for the point of a drill. What it cannot know is listed with every result: a bit that bends, wobbles or is worn, a part or an offcut that comes loose, a blank of another size than entered, a zero that is set wrong, and clamps that nobody placed. The moves that a G-code file adds between the cuts, up, across and down, are among the moves that are checked (#96). What the member does at a stop, and the way to the zero before the first move, are not. Jobs with two sides (#94): every setup is simulated on the blank as it lies after the turn of R-CAM-018, with the pin holes in it. The pins stand in every setup after the one that drills them, unless the blank stays as it lies. Nobody can measure how far a pin really stands out, so the result says which height was counted, and names a blank that nothing holds in its place.

**Verification.** GoogleTest keeps a pair of jobs for each kind, one wrong and one right, and runs them with and without drawing a picture, at 1x and at 50x; no part of the check uses the GPU. A sweep of the bit that is worked out apart from it in the test checks what is left. Cancelled and failed runs are tested as "not simulated". A job made to contain each problem is caught, and its corrected twin is clean.

---

### R-CAM-021 — Simulation playback and run time

**Requires:** R-CAM-020

**Requirement.** The member watches the stock being removed, can go to any moment, and sees how long each setup takes.

- The viewport must play the stock removal of the router table job at 60 frames a second on the minimum hardware.
- The simulation must show the state at any scrubber position within 100 ms, equal to the state reached by playing up to it.
- The simulation must estimate each setup's run time from the feeds, the rapid speed, acceleration, spindle starts and 30 s for each bit change, within 10% of an independent calculation that follows the same moves in small steps of time.
- The app window must offer play, pause, single steps and the speeds 1x, 10x, 50x and fit to 30 s, and must move in steps when the system asks for reduced motion.
- The simulation must start setup B from the stock that setup A left, turned over.

**Rationale.** The simulation is the preview for CAM (SRC-20#p23). The 60 frames a second are from SRC-15#p56. The 10%, the 100 ms and the 30 s are assumed.

**As built.** The time counts the speeding up and slowing down of every move, 3 s for each start of the spindle (**assumed**) and 30 s for each bit change. Where the machine profile gives no acceleration it counts with 400 mm/s², and the result says so. It was compared with a second calculation in the tests only: no other simulator and no real machine was at hand. Playing takes from the picture only the tiles whose heights changed. The frame rate was measured on one Mac and not on the minimum hardware.

**Verification.** A performance test, GoogleTest for the time and the states, and Qt Test for the controls. Both setups of the router table play one after the other and show two run times.

---

### R-CAM-022 — Workholding and grip check

**Requires:** R-CAM-002, R-CAM-020

**Requirement.** A casting is not a block. The grip is checked on the shape that really sits in the vise, and the clamps are part of what the simulation avoids.

- The toolpath engine must let the member choose spoilboard and clamps, a vise with soft jaws, or tape, and place clamps or pick the gripped face.
- The simulation must work out the contact area between the jaws and the stock body itself, not its bounding box.
- The simulation must warn when the contact is less than 50% of the jaw's area, when the gripped wall is thinner than 6 mm, or when the gripped face is an as-cast surface that is not flat within 0.5 mm, naming the cause and the value.
- The simulation must warn when a clamp or a jaw stands on a registration pin or where its hole is drilled, naming both, and when a vise holds a blank that is placed on registration pins.
- The toolpath engine must require the member to confirm a grip warning for this setup before posting, and must ask for the confirmation again when the stock, the part, the face, the workholding or a registration pin changes.
- The toolpath engine must ask for confirmation when no workholding has been chosen, when tape is chosen, and when a clamp or the gripped face is still missing, and must not treat missing workholding as a passed check.

**Rationale.** Soft jaws on a casting are a guess today (UF-43, SRC-22#p21). It is a warning and not a block, because HackCAD cannot measure clamping force. The three limits are assumed.

**As built.** A clamp is a box with its place on the blank, its two sizes and its height; a new one starts at 40 x 20 mm and 15 mm above the blank, which is a start to type over and not the size of a real clamp. Placed clamps need no confirmation unless one stands on a registration pin, and the text says that only the member can tell whether they hold tight. The jaws are 100 x 25 mm until other sizes are typed, and count as 50 mm thick (**assumed**); a surface within 0.5 mm of a jaw counts as touching it. What the vise looks like below its jaws is not known. The contact is measured on the blank as cast or as delivered; when the setup itself cuts at the jaws, a reason says that this is not counted. The job tells whether each setup is confirmed, and posting refuses a job with a setup that is not (#96).

**Verification.** GoogleTest with the as-cast plate and modified copies. The side plate in soft jaws on its rib side passes, and a thin flange does not.

---

### R-CAM-023 — Nothing unsafe can be posted

**Requires:** R-CAM-020, R-CAM-022, R-CAM-017, R-CAM-004

**Requirement.** HackCAD writes G-code only when every check passes. The check is made in the core each time files are requested. There is no setting, no shortcut and no administrator option that skips it, and a refusal writes nothing at all.

- The G-code post must refuse to post unless a complete simulation exists whose fingerprint equals the job's current inputs.
- The G-code post must refuse to post any setup of a job while the simulation of any of its setups holds a finding of any kind.
- The G-code post must refuse to post to a machine profile that is not Ready, and must name every value that the profile is missing.
- The G-code post must refuse to post when any operation has no tool, needs a bit, has no path, or is marked as a problem.
- The G-code post must refuse to post when any feed, plunge or spindle speed is not a finite number greater than zero, or is beyond the machine's limit at the time of posting.
- The G-code post must refuse to post when a pin check has failed or a grip warning has not been confirmed.
- The G-code post must make these checks itself on every request, whoever calls, and the core's interface must not offer a parameter that skips a posting check.
- The G-code post must return all reasons at once, each with a code, one plain sentence, and its setup, operation or profile value, and must not create, change or delete any file when it refuses.
- The app window must show every reason with a button that opens the place to fix it, and must leave out Save files while any reason exists.
- The G-code post must remember the fingerprint of the posted job, and the app window must say that the files no longer match when the job changes.
- The app window must name, before and after saving, the files of earlier posts of the job that are still there and that this post does not replace. It must warn not to run those that no longer match, and must not delete them.

**Rationale.** Wrong G-code can injure someone or crash a machine (SRC-15#p56), so this is the most important requirement in the CAM area. The check is in the core, because a button that is greyed out protects only that button. All reasons are listed together so that members do not fix one, try again and meet the next.

**As built.** A post always makes the files of the whole job. A number above the machine's limit does not reach the post: the path is planned with the lower limit, and the lower limit makes the simulation old. Besides the checks above, a job is refused for a setup in which nothing is cut, for a blank whose thickness at a cut is not certain, for a thread that the machine cannot cut, for a template that cannot be used and for a machine that is no longer there. What was posted is remembered on this computer for a project that has a file, and otherwise while the project is open. That goes for every file of the earlier posts too: when a job that had three files gets two, the third is named until somebody deletes it. A file that was moved, renamed or posted on another computer is not known.

**Verification.** GoogleTest has one refusing case for every reason, checks combinations, and calls the C interface directly. Each test also compares the output folder before and after. Qt Test checks the dialog. For each reason there is a job that is refused for it, and the folder is unchanged afterwards.

---

### R-CAM-024 — Motion rules in every G-code file

**Requires:** R-CAM-023

**Requirement.** Every file, for every machine, follows the same rules of movement: it states its units first, it goes up before it goes across, it never crosses the blank at rapid speed unless it is clear of everything, and it ends with the spindle off and the bit raised. The finished text is read back and compared with the plan before it is saved.

- The G-code post must write the units (G21 for mm, G20 for inches), absolute distance (G90), the XY plane (G17), feed per minute (G94) and the work offset before the first movement, and must not switch units within a file.
- The G-code post must write numbers with a full stop as the decimal sign, without exponents or separators, whatever the computer's language is, with 3 decimals in mm and 4 in inches.
- The G-code post must set the safe height to 10 mm above the highest point of the stock and the workholding, and must refuse to post when that height does not fit the machine's Z travel together with the deepest cut.
- The G-code post must make the first movement of a file, and the first after every bit change, a movement in Z alone to the safe height.
- The G-code post must write a rapid movement in X or Y only at or above the safe height.
- The G-code post must lower the tool at rapid speed to no less than 2 mm above the stock's highest point at that place, and must use the plunge feed below that point.
- The G-code post must start the spindle at the operation's speed and wait at least 3 s before any movement below the safe height, and must write a feed with the first cutting movement after every start or bit change.
- The G-code post must end every file with a move to the safe height, the spindle stopped and the end of program, and must not move to a home or machine position.
- The G-code post must not write G28, G30, G53, G92, G10 or any tool length command (G43, G43.1, G49) itself; such commands may only come from the machine's template.
- The G-code post must apply the profile's axis directions and scales to every coordinate, must swap G2 and G3 when an odd number of the axes in the arc's plane is reversed, and must write arcs as straight moves within 0.005 mm when the scales of those two axes differ.
- A scale is the factor by which the wanted way is multiplied. An axis that goes only 98 mm when it is told to go 100 mm needs 100/98.
- The G-code post must write G91.1, by which the centre of an arc counts from its start, before the first movement and after every bit change where the controller is known to have it. It must not write it otherwise.
- The G-code post must read its finished text back with a separate interpreter, treating the template's bit-change and probe blocks as unknown movement after which the position must be stated again, and must write no file when any position differs from the plan by more than 0.01 mm, when a coordinate is beyond the checked extent, or when the text breaks any of this requirement's rules of movement.
- The G-code post must write all files of a post or none, replacing existing files only after the member agrees.
- The G-code post must give every file of a post a name of its own, and must write no file when two names differ only in upper and lower case.
- The app window must propose the space's CNC folder for saving and let the member choose another.

**Rationale.** The sources ask for posting to be safe without naming each rule, so the rules are written out here. A comma in place of a full stop, a file in the wrong units, or an arc that turns the wrong way after an axis is flipped are known ways to crash a machine. Reading the file back guards against errors in the writer itself (SRC-29#p7 asks for comparison with a reference simulator). **Assumed:** the 10 mm and 2 mm heights, the 3 s waits and the 0.01 mm comparison.

**As built.** The moves of a file are the moves that were simulated, with the way up, across and down between the cuts, so the simulation also looks at those. The highest point of the stock at a place is taken as the top of the blank as it came, also where an earlier cut took wood away. That costs some time and never makes a fast move lower. When a file with the same name is there, the member can replace it, take a new name or cancel. A file is checked by reading it back; that finds an error of HackCAD, not a machine that is set up otherwise than its profile says. Grbl 1.1 has G91.1 and counts that way in any case (github.com/gnea/grbl, gcode.c, checked 2026-12-31). The generic form does not have the command, as not every controller knows it, so its arcs need a controller that counts centres from the start of the arc.

**Verification.** GoogleTest posts a range of jobs and inspects the text with the separate interpreter; a faulty writer is simulated to show that nothing is saved. The manual test runs the first file in air. An independent reader of any posted file finds no rapid movement below the safe height except straight up or down, and ends with the spindle off.

---

### R-CAM-025 — Dialect templates and the file's summary

**Requires:** R-CAM-024

**Requirement.** What differs between controllers (how a file starts, how it ends, how a bit is changed, how a probe is used) is kept in a template file. Templates hold text with named places, and no program code. Each G-code file begins with a summary that a person can read.

- The profile store must read a template as data with these blocks: start, end, spindle start, spindle stop, bit change, probe, and the file's extension, and must report a template with an unknown block or an unknown named place as invalid, with the line number.
- The profile store must allow only these named places: tool number, tool name, spindle speed, safe height, program name, units and wait time, and in the probe block alone probe depth and probe feed.
- The profile store must refuse a template whose start, end or spindle block moves X or Y, or in which any block changes units, or changes to incremental distance without changing back within the same block.
- The profile store must ship a generic RS-274 template that uses only G0, G1, G2, G3, G4, G17, G20, G21, G54, G90, G94, M0, M3, M5 and M2, and must not use canned drilling cycles or M6 in it.
- The G-code post must start every file with comments that give: the project and job, the setup and file number, the machine, that no air-cut test confirms the machine, as long as none does, the units, the stock's size, the zero in words, the flip sentence where there is one, each tool's number, name, drawer and speed, the dry-run state, the run time, the date and HackCAD's version.
- The G-code post must turn project names, tool names and every other text from the member into plain ASCII without round brackets, semicolons, percent signs or line breaks before writing them into a comment.
- The G-code post must keep every line at 70 characters or less.
- The profile store must refuse a template that holds `!`, `~` or `?` anywhere, also in a comment; with a command that neither the maker of its controller names nor the profile lists as known; or with a block other than the bit change and the probe that moves the machine or its zero away from the job.
- The profile store must refuse a command of which HackCAD does not know whether it starts the spindle, also when the profile lists it as known. It must refuse M3 and M4 outside the blocks that start the spindle.
- The G-code post must turn `!`, `~` and `?` in every text from the member into plain characters before writing them into a comment.

**Rationale.** Templates hold data only, as library items do (SRC-15#p58). The space's machines accept generic G-code (SRC-15#p55). The generic template leaves out canned cycles and M6 because many small controllers reject them. A project name such as "top) G0 Z-50" must not become a command. The length limit suits controllers with an 80-character line; it and the list of commands are assumed.

**As built.** Two kinds of controller are known: a generic one, with the commands of the generic template only, and Grbl 1.1, with the commands that its makers list. Grbl takes lines of up to 80 characters, does not know M6, G43 or canned cycles, and obeys `!`, `~` and `?` at once wherever they stand, also in a comment (github.com/gnea/grbl, documentation and source of version 1.1, checked 2026-12-31). A profile can name further commands that its controller or sending program takes, but only those whose effect HackCAD knows: G43, G64, G92.2, G92.3, G97, G98, G99, M6 and M7 besides those of the two controllers. M13, M14, macros and calls of other programs are refused however they are written, as M013 or m13 too. A template with a fault is named with its block and line; an unknown block is named without a line.

**Verification.** GoogleTest covers valid and invalid templates, the summary's contents and hostile names. A machinist can tell from the first lines of a file which side, bits and zero it needs.

---

### R-CAM-026 — Bit changes follow the machine's profile

**Requires:** R-CAM-024, R-CAM-025

**Requirement.** A machine profile says whether a job is written as one file per setup, with the bit changes inside it, or as one file per bit for machines that cannot change during a job. What happens at a change comes from the machine's template. HackCAD itself makes sure that the bit is clear of the work, that the spindle is stopped, and that the length of the old bit is never used for the new one. The commands are never guessed: a template with an empty bit-change block is invalid, its profile cannot be Ready, and nothing can be posted to it, not even a job with a single bit.

- The G-code post must write one file per setup, with the bit changes inside it, for a profile in the mode "one file per setup", and one file per bit in running order, numbered from 01, for a profile in the mode "one file per bit".
- The G-code post must write these steps before every bit change, in this order: a move in Z alone to the safe height, the spindle stopped, and a wait of at least 3 s.
- The G-code post must write at the change exactly the template's bit-change block with its named places filled in, and must not write M6, a pause, a probing move or any other command in place of a block that is empty.
- The G-code post must write these steps after every bit change, in this order: units, absolute distance, plane and work offset again; a move in Z alone to the safe height; the spindle started at the new speed with its wait; the move in X and Y; and only then the move down.
- The G-code post must treat Z as unknown after a bit change until the block says how it was measured again (by the bitsetter, or by the member touching off at the pause), and must not write or work out a tool length or a Z offset of its own.
- The profile store must keep a template in the mode "one file per setup" invalid unless its bit-change block is not empty and declares how Z is measured again (by a bitsetter or by hand) and, for a bitsetter, who starts the measurement, the G-code or the controller.
- The G-code post must refuse a post, or a one-file-per-bit file after the first, that needs Z touched off by hand on a surface that an earlier operation has cut away, and must offer a zero at the bottom of the stock in that case.
- The G-code post must write, for a profile whose spindle is switched by hand, a program stop (M0) at the safe height with a comment at every point where the spindle has to start or stop, telling the member to switch it on at the stated speed or off, including at the start and the end of the file.
- The G-code post must write no bit change into a one-file-per-bit file, and must state in its summary which bit to fit and that Z must be touched off before it runs.
- The profile store must keep a template in the mode "one file per setup" invalid when its bit-change block holds neither a program stop (M0) nor a tool change (M6) that the profile lists as known.
- The G-code post must refuse a job with a tapping operation unless the profile allows tapping, the G-code switches the spindle, and the template has a block that turns the spindle backwards.
- The app window must say, where Z is touched off by hand at a stop, that not every sending program allows that, and what to do when it does not.

**Rationale.** A bit that is 10 mm longer than the last one is driven 10 mm into the work, or the table, if the old length is kept. That is why no length is carried over and why an incomplete template blocks posting instead of falling back on a common command such as M6, which another controller might ignore or interpret differently. The mode "one file per bit" replaces the per-tool files of SRC-21#p14 for machines that cannot change during a job. For the Shapeoko, the space's sender is **assumed** to allow Z to be touched off at a program stop; the manual test of the shipped profile confirms it.

**As built.** Whether Z can be touched off at a program stop is **not confirmed** for the Shapeoko. Grbl by itself accepts no jogging while a program is held at M0 (source of version 1.1, checked 2026-12-31), so it depends on what the sending program does, and no page of Carbide 3D was found that says it. The dialog, the setup sheet and the manual test therefore tell the member to try it in the dry run; if it does not work, the profile has to say one file per bit. The block for a probe is checked but never written: a machine that measures with a probe is treated as one where Z is touched off by hand. The Shapeoko's spindle cannot turn backwards by itself, so a job with a thread is refused there.

**Verification.** GoogleTest uses a made-up test template for machines with a bitsetter, because no shipped machine has one. It covers the order of the steps, empty and incomplete blocks and both file modes. One change is also tried by hand on the Shapeoko. In every file with more than one bit, an independent reader finds each change made at the safe height, with the spindle stopped, and the spindle running again before the bit goes down.

---

### R-CAM-027 — Dry run on by default for a first job

**Requires:** R-CAM-024

**Requirement.** A dry run is the real job, raised so far that the bit only cuts air, with the spindle off. It stays on by default until the member has said that a dry run went well on that machine.

- The G-code post must raise every Z coordinate of a dry run by one fixed amount: the deepest cut, plus the height of the highest workholding above the stock, plus 10 mm, so that the lowest point is at least 10 mm above both.
- The G-code post must not write any spindle start in a dry run, and must tell the member to leave the spindle off where it is switched by hand.
- The G-code post must keep the bit changes, the X and Y movements and the feeds of the real job in a dry run.
- The G-code post must start a dry-run file with the comment DRY RUN, and must end a dry-run file's name with -DRYRUN.
- The profile store must keep, for each member and each machine, whether a dry run has been confirmed, and must turn dry run on by default until that member has confirmed one there.
- The profile store must forget the confirmation when anything in the machine's profile changes that changes what a file does: travel, axis directions, scales, units, file mode, template and controller, spindle, speeds and feeds, probe, how Z is set and measured, and tapping.
- The G-code post must apply all posting checks to a dry run, including the Z travel from the zero point up to the raised safe height, and must refuse a dry run that does not fit, with both values.
- The app window must ask before a first job is posted with dry run off, with Keep dry run as the default answer, and must not let Enter or Escape choose to cut.

**Rationale.** Today a first file goes straight to cutting (UF-34, SRC-20#p27). The first runs at the space are made in air with a member present (SRC-29#p9). The spindle is off as in the air-cut test (SRC-16#p27). "First job" is **assumed** to last until the member confirms a dry run, because saving a file does not show that it was run. The 10 mm is taken from the air-cut test.

**As built.** The confirmation is kept in the settings of the member on this computer. The check box for it is there only after dry-run files were saved for the machine as it is now, and it asks for a run that the member watched. An answer to the question counts only while the dialog is open. The profile is compared as a whole, so that a value added later counts too. Only its name, its sources and what is there to plan with, such as the acceleration, are left out.

**Verification.** GoogleTest checks heights and commands with the separate interpreter. Qt Test checks the defaults and the keys. The manual test watches a run over a blank. The lowest point of a dry run's path is 10 mm above the blank, and no command starts the spindle.

---

### R-CAM-028 — One-page setup sheet

**Requires:** R-CAM-026, R-CAM-027, R-CAM-018

**Requirement.** A printed page goes to the machine with the files. It is made from the same data as the files, so the two cannot disagree.

- The drawing engine must make a sheet with the project, the machine, the file names, the blank, the zero marked on a picture of the blank, the numbered steps, the flip sentence, the bits with drawer, speed and stick-out, and the run times.
- The drawing engine must state how much free space is needed from zero in +X, -X, +Y, -Y, +Z and -Z, with the note that HackCAD cannot check where the blank sits on the machine.
- The drawing engine must include the safety check: eye and ear protection, clamps clear of the path, emergency stop within reach, another person present for a first run, and for a spindle switched by hand, when to switch it.
- The drawing engine must describe the steps for the file mode that was posted, including when Z is touched off or measured again.
- The drawing engine must mark a sheet for dry-run files with DRY RUN, and must not print a sheet for a job that cannot be posted.
- The drawing engine must fit two setups and eight bits on one Letter or A4 page at a text size of at least 9 pt, and must number the pages if more are needed.
- The drawing engine must add for a job with an isolation the checks of a circuit board: the blank flat and measured, dust extraction and a mask, and the nets tested with a meter afterwards.

**Rationale.** The sheet "carries the whole procedure to the machine on one page" (SRC-20#p28). The free space matters because software can check the size of a job but not its position. The text size and the limit of eight bits are assumed.

**As built.** The sheet is drawn by the app window from the answer of the G-code post, and its preview is the page that is printed. The pictures become smaller before a second page is begun. The sheet names the files that were saved last; before that it says that they are not saved yet. That the pins need the most room below the zero is checked in the core. The checks of a circuit board stand in a box of their own, so that the page of every other job stays as it is (#100).

**Verification.** GoogleTest reads the generated PDF's text. A manual test has another member follow the sheet. Someone who has not seen the screen can run both sides from the sheet.

---

### R-CAM-029 — Guided setup of an unknown machine

**Requires:** R-CAM-004, R-CAM-026

**Requirement.** A wizard asks for what HackCAD must know about a machine and explains how to measure it. Nothing is filled in with a guess. An incomplete machine opens at its first missing value.

- The app window must ask in this order for a starting template or a machine to copy, travel in X, Y and Z, units and maximum feeds, the spindle's range and who starts the spindle, the way bits are changed and Z is measured again, and probe support.
- The app window must show empty fields for values that are not known, must not suggest a travel, and must not copy travel, the directions and scales of the axes, or an air-cut confirmation from another machine. It must say that the commands for a bit change are copied and that the air-cut test does not test them.
- The profile store must refuse a travel outside 10 to 5000 mm or a feed outside 1 to 50000 mm/min, and must show the value in the other unit to expose a mistake between inches and mm.
- The app window must open an incomplete profile at its first missing value, and must keep what was entered when the wizard is closed.
- The profile store must save a profile to the space library only when it is Ready, with the member's name and the date, and must let a profile that is Not ready be kept in the member's own library.
- The profile store must keep every earlier version when a shared profile is replaced, and must show who changed what. It must not replace one that differs from the one the member's profile was made from before the member has seen its version and agreed.

**Rationale.** The source copies a known machine as a base (SRC-16#p27). Travel is left out of the copy, because a wrong travel is worse than none. The accepted ranges are assumed.

**Verification.** Qt Test walks through the wizard; GoogleTest covers limits and saving. An incomplete profile becomes Ready only after its travel, feeds, spindle and bit-change commands are supplied and the air-cut test is confirmed.

---

### R-CAM-030 — Air-cut test and corrections

**Requires:** R-CAM-029, R-CAM-024

**Requirement.** A short file that cannot cut shows whether the machine moves the right way, the right distance, and in round circles. What the member saw corrects the profile. The test has to be passed again after every correction.

- The G-code post must write a test that goes up, right and back by 1 mm each, slowly and with a wait after each, then by 4 mm each at 60 mm/min or less, then up by 20 mm, and stops (M0) after each of these three parts. Then it draws a 50 mm square and a 50 mm circle 10 mm above zero. No point is below zero, the spindle is not started, no bit is changed, and the feed is at most 500 mm/min or the machine's maximum if that is lower. The file is read back, and refused when a stop, a wait or a slow move is missing.
- The G-code post must refuse to write the test while any travel, feed or unit is missing, or when the travel is too small for it (60 mm in X, Y and Z).
- The G-code post must be able to write the test for a profile whose only missing parts are the bit-change block and the air-cut confirmation, because the test uses neither.
- The profile store must reverse an axis that the member reports as moving the wrong way.
- The profile store must correct the scale of X, Y and Z by intended length / measured length when the difference is more than 0.5 mm and 5% or less, and must refuse to correct a larger difference, sending the member back to the units and naming the steps per millimetre in the controller as the usual cause. A test that was stopped because the machine went much too far must be reportable without lengths.
- The profile store must record the air cut as confirmed only when every axis moved the right way, both sides measure 50 mm within 0.5 mm, the Z movement between the second and the third stop measures 20 mm within 0.5 mm, and the circle was round, all in the same test, which is the one saved last and after the last correction. It must say what the error that can remain means in a deep cut.
- The profile store must require a new test after any change to travel, units, axis directions, scales or the start block.
- The G-code post must give every test a number, in the file's name and its first line. The member is asked for the number in the first line of the file on the controller, and the profile store must refuse a report on any other test than the last. A later bad test must take a confirmation back, also for a machine that comes with HackCAD.
- The heading of the test and the wizard must tell the free room to measure around the zero, all moves and stops in the order of the file, and when to stop. At least 30 mm must be free in every direction. They say that the paper comes under the pen only at the third stop, and that the square is measured only after the end of the file. The heading states the units.
- The heading of every job file, the post dialog, the question before cutting for real and the setup sheet must say that no air-cut test confirms the machine, as long as none does, and that a test was saved and never reported.
- When a shared machine fails a test, the profile store must take the confirmation from the machine in the space library too, as a new version with who, when and what was wrong. It must not do so when somebody has changed that machine since. The failure counts for the version that another member has of the same machine too, until a new test of that member confirms it. The member who reported it is told for whom the machine is stopped and who still has to be told.
- When a bad result cannot be saved, the machine must count as not ready until HackCAD is closed or the result is saved, and the member is told.

**Rationale.** The test and its corrections come from UC-19 (SRC-15#p56, SRC-16#p27). Scaling away a large error would hide a mistake in the units, which is a factor of 25.4. The 5%, the 0.5 mm and the feed limit are assumed. The test may run before the bit-change commands are known, so that the travel and directions of a new machine can be proved early; it still cannot be posted to.

**As built.** Nothing long moves before somebody has judged a short move by eye and pressed resume. In the least free room that the heading accepts (30 mm in every direction) a machine stays inside until the first stop when it goes up to 30 times too far, and until the second stop up to 6 times, also when Z runs backwards; an axis that is not more than 6 mm from the zero there is at most 1.2 times too far, and stays inside to the end. In the room that the heading recommends, 2.4 times too far along X and Y and 1.8 times along Z stay inside even when nobody stops the machine. A Z that runs backwards on a controller that also takes millimetres for inches goes down 25.4 mm with the first move, in 6 seconds or more, and then stands still for 5 seconds. That is why 30 mm must be free below too, and why a machine with less than 60 mm of travel in Z gets no test. A ruler reads to about half a millimetre, so Z is measured over 20 mm and a smaller difference is not corrected. A reading that is off by more can still correct a right axis or confirm a wrong one. The 1 mm, 4 mm, 5 s, 60 mm/min and 0.5 mm are assumed. The files state their units themselves, so that other units in the profile seldom change where a machine goes; the steps per millimetre in its controller do. The warning of others takes only the confirmation away: the corrected values are not proved yet, and stay with the member until a good test. The failure of somebody else is known by its version in the space: it stops every version of a member that is older, also after the space has a repaired one, because the repair says nothing of that version. A test that was saved before is no answer to it. A member whose space library cannot be reached does not learn of it, and a machine that somebody made from the shared one under another name is not stopped; the member who reported the failure is asked to tell them.

**Verification.** GoogleTest checks the text with the separate interpreter and applies corrections. The manual test runs on the Shapeoko, set up as if it were unknown. A machine with X reversed passes on the second test, and its circle still runs in the right direction.

---

### R-CAM-031 — Grayscale image to relief body

**Requires:** R-CAM-002

**Requirement.** The shade of each pixel becomes a depth. The relief that results is a body like any other, so it can be trimmed or combined with a pocket.

- The importer and exporter must read PNG pictures, and TIFF pictures that are plain or packed with LZW or Deflate, in 8 and 16 bits by itself, and take the pixels of a JPEG picture from a shell that can read one; it must turn colours into grey by luminance, the same on every computer, and must keep all 16 bits where they exist.
- The toolpath engine must set the depth in proportion to the grey value between 0 and the maximum depth, with white high by default, and black high when chosen.
- The toolpath engine must take the width from the middle of the first column to the middle of the last one, must keep the picture's proportions unless the member unlinks width and height, and must refuse a width, a height, a depth or a base that is not greater than zero.
- The toolpath engine must refuse a depth plus base that is greater than the stock's thickness, when one is given.
- The toolpath engine must apply smoothing up to a quarter and edge fade up to half of the shorter side, without exceeding the original highest and lowest depth.
- The toolpath engine must make the relief a body that can be trimmed by a sketch, combined with a pocket, and placed on a flat face, on a cylinder or on a cone. Without a face it lies under the XY plane, with its middle at the origin.
- The importer and exporter must refuse a file that cannot be read, is empty or has more than 100 million pixels, with the reason, and leave the project unchanged.
- The toolpath engine must keep the samples of the picture in the project, at most 1 048 576 of them, and nothing else of the file, so that a relief is rebuilt and changed without it.
- The toolpath engine must tell how far the relief is off the samples, and must say wherever a relief could be expected to be milled that it is not milled yet.

**Rationale.** A 16-bit picture avoids visible steps (SRC-16#p25): over 10 mm, 8 bits give steps of 0.04 mm. White high and the pixel limit are assumed. The project keeps samples and not the file, because a file can hold a place, a name or a date, and because every system unpacks a JPEG a little differently. The body is one smooth surface and not a facet for each pixel, because the kernel takes seconds and gigabytes for a few thousand facets; the page Reliefs of the implementation site has the measurements.

**Verification.** GoogleTest uses generated pictures with known values and damaged files, and files written by another program. A black-to-white ramp gives an even slope from the full depth to zero.

---

### R-CAM-032 — Depth map from a model or mesh

**Requires:** R-CAM-031

**Requirement.** A sculpted shape seen from above becomes a relief without being modelled again.

- The toolpath engine must make a depth map from a body or an imported mesh by measuring its highest surface along a chosen direction on a grid of 0.1 mm by default, and a coarser one for a large model, which it tells.
- The toolpath engine must scale the depth to the chosen maximum while the proportions in width and height are kept, and must offer true scale.
- The toolpath engine must work with a mesh that has holes or flipped faces, and must treat places without a surface as the base.
- The toolpath engine must report surfaces hidden under an overhang as "not carved", with their share of the area.
- The toolpath engine must be able to save the depth map as a 16-bit PNG.
- The toolpath engine must keep a relief as it is when its model changes, and must refuse a model that is flat from the chosen side.

**Rationale.** Members sculpt in Blender (SRC-15#p55), and those meshes are often not closed. The 0.1 mm grid is the resolution in the performance target (SRC-15#p56).

**Verification.** GoogleTest compares with exact heights. A half sphere gives a map whose heights match the sphere.

---

### R-CAM-033 — Relief roughing and finishing

**Requires:** R-CAM-031, R-CAM-020

**Requirement.** A flat bit first removes most of the material and leaves a thin layer. A ball-shaped bit then follows the surface.

- The toolpath engine must create a roughing operation with a flat bit that leaves 0.5 mm by default, and a finishing operation with a ball or tapered ball nose.
- The toolpath engine must rough in layers no deeper than the depth per pass, and must not cut below the surface plus the layer to be left.
- The toolpath engine must place the finishing bit so that no part of it cuts more than 0.02 mm below the surface.
- The toolpath engine must default the finishing stepover to 10% of the bit's diameter, accept 2% to 50%, and show the height of the ridges that it leaves.
- The toolpath engine must refuse a finishing operation without roughing when the finishing bit would cut deeper than its cutting length or twice its diameter in one pass.
- The toolpath engine must use a library for the 3D cutter positions only after it has been evaluated and recorded under ADR-5, and must keep that library behind an interface of its own.

**Rationale.** Two stages are standard for wood reliefs (SRC-15#p55). OpenCAMLib is the proposed library (SRC-15#p43); it has to be evaluated first. The defaults are assumed.

**Verification.** GoogleTest compares the cut with the surface. The simulated relief is within 0.02 mm of the surface wherever the bit can reach, apart from the ridges shown.

---

### R-CAM-034 — Lost detail and relief calculation time

**Requires:** R-CAM-033

**Requirement.** Members see what a bit cannot carve before the machine starts. Long calculations do not hold up the rest of the app.

- The toolpath engine must recommend the largest finishing bit that keeps at least 95% of the relief's area within 0.1 mm, from the bits that the space owns.
- The toolpath engine must mark the places where the chosen bit leaves more than 0.1 mm, and must offer the next smaller bit that is owned.
- The toolpath engine must calculate a relief of 300 x 300 mm at 0.1 mm in under 60 s on the minimum hardware.
- The toolpath engine must calculate in the background with its progress, must stop within 1 s when cancelled, and must keep a cancelled operation as "not calculated" without a partial path.

**Rationale.** SRC-16#p25 asks for the check against the finest detail, and SRC-15#p56 for the 60 s and cancelling. The limits of 95% and 0.1 mm are assumed.

**Verification.** GoogleTest with generated grooves; a performance test in CI. Fine engraving in a relief is marked as lost with a 6 mm ball nose, and not with a 1 mm one.

---

### R-CAM-035 — Isolation cuts around copper

**Requires:** R-CAM-014

**Requirement.** Instead of etching, a V-bit cuts the copper away around every trace and pad. The width of the cut depends on the bit's angle, its tip and the depth. Where two traces are closer than that width, the bit would cut into copper, so the gap is marked and not cut in silence.

- The toolpath engine must accept copper, hole and outline layers from imported SVG or DXF files assigned to those roles, should accept them from a board of the project, and must refuse an outline that is open or crosses itself and report it by layer and place.
- The toolpath engine must work out the width of one pass as tip width + 2 x depth x tan(angle / 2).
- The toolpath engine must cut the first pass so that its inner edge follows the copper, and further passes outwards with the chosen overlap, so that n passes clear w + (n - 1) x w x (1 - overlap); the defaults are 3 passes and 50%.
- The toolpath engine must not remove copper that belongs to a trace or pad by more than 0.02 mm.
- The toolpath engine must mark every gap between different nets that is narrower than one pass by more than 0.005 mm, with both widths, must count each separate piece of copper as a net, must leave such a gap uncut, and must treat it as a finding that blocks posting.
- The toolpath engine must offer an owned bit, or a smaller depth down to the copper's thickness plus 0.03 mm, that would fit the narrowest gap, if there is one.
- The toolpath engine must refuse a depth less than the copper's thickness (0.035 mm by default) or greater than 0.5 mm.
- The toolpath engine must name what a layer has and HackCAD does not read as drawn, by kind, count and the place of the first, and must refuse a copper layer in which that may be a filled shape, a clip path, a mask, a line of uneven width, a line that is stretched by a scale or as wide as the screen says, a style sheet in another file, a rule of a style sheet (named by its selector), a colour that it does not know or a path that ends at a mistake. It must name hidden things of a DXF file, and the number of texts that are left out of the holes and the outline, without refusing them.
- The toolpath engine must refuse a copper layer with white over copper, however the file writes white, with the place, except a drill mark inside a pad, and must name the colours of a copper layer that has more than one, since all count as copper.
- The toolpath engine must say that it cannot tell which way round the bottom is when the holes fit it both ways or there are none, must say so when none of the holes meets the copper of a side, and must show one side of the copper as seen from above.
- The toolpath engine must warn when Z is not zeroed on the copper that the thickness of the blank has to be measured.
- The app window must say where the job is made and at the isolation that the dust is harmful, and at the isolation what the calculation does not know: whether the blank is flat, the tip and the zero are right, and the files match the drawing.
- The toolpath engine must say how it reads the lines of a copper layer that holds nothing but closed lines of 0.1 mm or more, with their width and the place of the first, as traces unless the member chooses edges. It must not make a job while all of them have one width of up to 0.5 mm and the member has not chosen whether they are traces or the edges of copper. Rings around holes whose copper reaches the hole are pads, and nothing is asked about them.

**Rationale.** An uncut gap is a short circuit, so it has to block posting (SRC-16#p26). **Assumed:** 3 passes, 50% overlap, the depth limits, and a tip of 0.1 mm for the night light's 30° V-bit; its source gives no tip width (SRC-21#p2). The layers come from files (#100) or from a board of the project (#125), which gives the same copper. A file does not name its nets, so a trace that is broken by mistake counts as two. A gap that is at most 0.005 mm narrower than the pass is cut, and each side loses less than that; the value is assumed. With an overlap under 50%, thin threads of copper can stay between passes. The simulation checks the finished moves against the copper once more.

**What a file says and HackCAD does not read.** Copper that is left out is cut away, and copper that is invented joins two nets; neither shows in the paths. So nothing is left out without a word. In DXF, `SOLID` and `TRACE` are read as filled shapes; `HATCH` and every other kind is named. In SVG, a line without length is a dot with the shape of its cap, and what is fully transparent is not there; half transparent shapes count as copper, with a note. White over copper is refused and not taken away. Colours are compared by their value; a gap painted in any other colour than white counts as copper, and the note with the colours is the only sign of it. In a DXF file the colour is that of the thing itself, of its layer or of the block around it (#445). What a DXF file hides, by its layer, by itself or on a paper layout, is not copper and is named with its place. Line weights of a DXF file are not read: they are for the print, and a line has the width of its polyline. Which way round a bottom is, is judged by the holes that hit copper; on a board that is the same both ways nothing can be judged, and the member has to compare the picture. The words about dust are general and give no limits, because no source for them was at hand. A copper area can be drawn as its contour with a thin line, and the same lines can be traces. Read wrongly, the area is milled away but for a thin ring, or a ring becomes an area. A line that ends or a filled shape shows that the file draws copper as it is; a file with nothing but closed lines of one thin width shows nothing, so the member is asked (#443). The limit of 0.5 mm is ours. Closed thin lines beside filled shapes or open lines are read as traces without a question.

**Verification.** GoogleTest works out widths by formula and floods the copper after the cut to look for connections, also on random copper on both sides, on a raster that shares nothing with the calculation. After isolation, every net is separated from its neighbours in the simulation, or the gap is named.

---

### R-CAM-036 — Board sequence: drilling, flip and outline

**Requires:** R-CAM-035, R-CAM-017, R-CAM-011

**Requirement.** The board is held by its blank until the last cut. Copper is isolated first, then holes are drilled from small to large, and the outline comes last.

- The toolpath engine must order a single-sided board as isolation, one drilling operation per hole size from the smallest up, and the outline with tabs.
- The toolpath engine must order a double-sided board as pin holes and top isolation in setup A, and bottom isolation, drilling and the outline in setup B, flipped on X by default.
- The toolpath engine must turn the bottom copper over to match the flip, so that the pads of both sides are concentric with their holes within 0.05 mm.
- The toolpath engine must drill with an owned drill within 0.05 mm of the hole's size, or mark the operation "needs a bit" and name the nearest one.
- The toolpath engine must cut the outline with a bit of at most 2 mm by default, with four tabs of 2 x 0.5 mm, and must keep the outline cut 0.2 mm or more away from copper, reporting where that is not possible.
- The toolpath engine must drill 0.5 mm into the spoilboard and no deeper.
- The toolpath engine must turn a board with copper on the bottom alone over for its one setup, and order it like a single-sided board.
- The toolpath engine must name a hole that cuts more than 0.02 mm into copper that is not its own pad, with its place, and treat it as a finding that blocks posting.
- The toolpath engine must name every hole that has no copper on either side, with its place, and must not block the job for it: a hole for a screw is right that way, a hole for the leg of a part is not.
- The toolpath engine must say for a board with copper on both sides and holes that the holes are not plated, so that the sides have to be joined by hand.
- The toolpath engine must cut an opening inside the board after the holes and before the outline, with tabs of the same size as those of the outline, so that the piece inside does not come loose under the bit.
- The toolpath engine must lower the number of tabs that nobody typed to what finds room, and must name with its place a piece that is left without tabs.
- The toolpath engine must name every hole, opening and outline that does not go through the board, before the files are written.
- The toolpath engine must hold back holes, openings and the outline of a board with copper when it cannot be worked out where the copper lies, for example after the body of the board was changed in Model.
- The toolpath engine must name a hole that is drawn as a ring with a line wider than 0.05 mm, with its place and its size inside the line, at the middle of it and outside. It must say which of the three was taken, and must not make a job while such a line is wider than 0.1 mm and the member has not chosen one.
- The toolpath engine must keep what the member chose about the lines of a layer with the board, and use it for the next file of that layer with the same name until the member chooses otherwise.

**Rationale.** "Drilling comes before the outline, so the board stays held down until the last cut" (SRC-21#p14). The hole counts of the test board are from SRC-21#p13. The order of the double-sided board follows SRC-16#p26. The sizes of the tabs and distances are assumed. As built (#100), the drill that is used counts for its hole, also when it is up to 0.05 mm wider. Copper too near to the outline is a warning and does not block posting; the distance is there for a clean edge. Openings got no tabs and came before the holes until #125 (#441). A hole drawn as a wide ring was read at the middle of its line without a word until #442. A file does not say which edge of a line is the hole, and with a line of 0.3 mm the sizes differ by up to 0.6 mm, so the member is asked once for the whole file. The limits are ours: a line of 0.05 mm changes no drill, as a drill may differ as much from its hole, and up to 0.1 mm a line is taken for a pen that marks the edge, at the middle of it, with a note. A hole that stays blind is named and not refused, as a member may want it. Until a review (#125), a small opening blocked the whole job because its four tabs did not fit. No board has been milled yet.

**Verification.** GoogleTest with a board of the night light's size and the double-sided handheld board. The board milled at the space is the stage gate. A board with 12 holes of 0.9 mm and 30 of 1.0 mm gives a job of four operations; the night light as built has three hole sizes (R-ELEC-016).

---

### R-CAM-037 — Height map for shallow cuts

**Requires:** R-CAM-035, R-CAM-025, R-CAM-029

**Requirement.** Copper-clad is never perfectly flat. Its height is measured on a grid, and the isolation cut follows it. A machine with a probe measures by itself; without one the member lowers the bit by hand at each point.

- The toolpath engine must offer a grid of 5 x 3 points by default, from 2 x 2 to 20 x 20, over the area to be isolated, and must keep one height map for each setup, so that the heights of one side are never used for the other.
- The G-code post must write a probing file only for a profile with probe support and a probe block in its template. It must use the manual Z-touch steps otherwise, and must offer them on a machine with a probe too.
- The G-code post must move between probe points at the safe height, and must limit each probing move to 3 mm below zero, with the spindle off. The program must stop with an error when a probing move ends without contact.
- As a probe block the G-code post must accept only the one line `G38.2 Z{probe_depth} F{probe_feed}`, with G90, G94 and G4 beside it. It must write no probing file for a machine whose setup is not finished, and must read each probing file back before it is given out.
- The toolpath engine must accept results from a file with exactly X, Y and Z per line, in this order, from the zero of the setup, or typed values, each in mm or inch as the member says. It must refuse results that are not finite, that do not match the grid within 0.5 mm, or that are more than 1.5 mm from zero.
- The toolpath engine must take heights as counted from Z zero, upwards positive, after the scale and the direction of the machine's Z axis, and must refuse a height map while Z zero is not on top of the blank.
- The toolpath engine must correct Z by bilinear interpolation between the points, dividing moves so that the error is at most 0.01 mm, and must apply the height map only to isolation cuts. Every move of an isolation through the air must stay above the copper as measured, also at a place that is 1.5 mm high.
- The G-code post must name one spot where Z is set: before measuring, before the cut and after every bit change that is set by hand. It must do so in the dialog, the probing file, the setup sheet, the posting notes, the heading of the file and beside each such stop that comes before a cut which follows the map. It must refuse the map when that spot is cut away or a clamp stands there.
- The toolpath engine must ask for a confirmation in three cases: a height differs by more than 0.3 mm from what the points around it suggest; two neighbouring points differ by more than 0.5 mm; or the measured surface at the zero of the job is more than 0.3 mm from 0. When the zero lies outside the grid, the nearest place of the grid counts, and the limit grows by 0.005 mm for each mm between them, up to 0.6 mm.
- Once all points are known, the toolpath engine must ask once for the whole map when a height is more than 0.6 mm from 0, and once when heights other than 0 were entered in another unit than the machine's, with one of them in both units.
- Each question must name the height and what was entered, with its unit. There is no G-code while a question is open, and any change of a height asks again.
- The toolpath engine must refuse heights, results and confirmations that were entered for another number of columns or rows than the grid has now, and must change nothing then.
- The toolpath engine must mark a point that lies nearer to a place cut away before than the radius of the bit and 0.1 mm. The G-code post must write no probing file while a point is marked, and no G-code while a marked point has a height.
- While the height map is on, the toolpath engine must ask for a depth of at least the copper and 0.01 mm.
- The toolpath engine must name the setup and how the blank lies in it where heights are typed and loaded. The G-code post must give the lowest and the highest height in mm, and in inches too for a machine in inches.
- The toolpath engine must keep a height map on, without heights, when it cannot be read from the project, and say so.
- The toolpath engine must not extrapolate beyond the grid; the job is refused when isolation lies outside it.
- The G-code post must check the posted isolation against the measured surface and refuse the file when it does not follow it. In a dry run it must follow the map too, in the air above it.
- The G-code post must block posting while a height map is on and incomplete. It must discard the measured heights and say why when the zero, the blank, the machine, the side that lies up, the clamps and pins, the board or the grid changes.

**Rationale.** UF-63 asks for the fallback without a probe, and SRC-19#p25 uses a 5 x 3 grid on a machine with a probe. Controllers differ in their probe command, so it must come from the template; without one, the manual steps are used. A map of another blank is worse than none. The limits are assumed.

**As built.** The probing move is G38.2, which goes towards the blank, stops on contact and reports an error when there was none (linuxcnc.org/docs/html/gcode/g-code.html#gcode:g38, and for Grbl 1.1 alarm 5 of its interface description at github.com/gnea/grbl/wiki, checked 2027-01-01). G38.3, which goes on without an error, is refused. Its feed is 50 mm/min, an assumed value. No profile that HackCAD ships is marked as having a probe, because none was confirmed on a machine, so all of them use the manual steps. Lines with nine numbers, as a log of LinuxCNC has them, and the `[PRB:` lines of Grbl are refused with a sentence, because they count from other zeros. The zero at the machine itself cannot be seen by HackCAD: when a member sets it again there without a change in the job, HackCAD can only say where to do it. Z may be set again, as every bit change needs it, but at the same spot and in the same way. The limits of the questions and the 0.1 mm beside a cut are values of our own. The questions about the zero and the neighbours were added after a safety review, because a whole block of heights in the wrong unit agrees with itself. The questions about the unit and about heights far from 0 followed a later review, because an even slope in the wrong unit has no point that stands out. What does not fit the zero and what is far from 0 are asked in one question. In calculated trials with 5 x 3 points, an error that makes the board look flatter was taken without a question up to 0.4 mm at one point and 0.8 mm when all were shifted alike. Heights read in inches and left on mm are 25 times too small, and nothing asks about them. A board that is tilted by 0.3 mm over its length is not asked about. A wrong sign on all heights of a board that is nearly flat cannot be detected, so the dialog says which sign lower copper has. In a grid of 2 x 2 points nothing tells which of them is wrong, so all four are asked about.

**Verification.** GoogleTest with a tilted plane and wrong results; a manual test on the machine. On a tilted test plane, the isolation's depth below the surface stays the same over the whole board.

---

### R-CAM-038 — Mill this board

**Requires:** R-CAM-036, R-CAM-026

**Requirement.** One action on a board designed in HackCAD makes the whole job and keeps it in step with the board.

- The toolpath engine must make a complete job from a board with one action: the space's board-milling machine, copper-clad stock of the board's thickness with a margin of at least 12.35 mm if pins are needed, the zero, and the operations of the board sequence.
- The toolpath engine must choose the machine that the space library marks for circuit boards, and must ask when there is none or more than one.
- The toolpath engine must make the affected operations again when traces, holes, the outline or the board's rules change, keeping the member's changes to bits, feeds, passes and tabs.
- The toolpath engine must mark the simulation out of date after every change to the board's geometry.
- The toolpath engine must keep a job for viewing after its board was deleted, and must refuse to post such a job.
- The G-code post must write the board's job as one file per side with the bit changes inside it for a profile in the mode "one file per setup", and must refuse a board's job while its machine profile is not Ready.
- When the job is made again, the toolpath engine must make the registration pins anew when one stands in or too near the board or its copper, or in the way of the outline bit, and must refuse with the reason when no good place for them exists. Pins that are still right stay.
- The toolpath engine must make a typed depth that went through the board before go through it after the board changed its thickness.
- The toolpath engine must tell the member what it changed by itself, in the job and before the files are written. When pins moved it must warn not to use pin holes that were drilled before.
- The G-code post must refuse a board's job in which the hole of a pin goes through the board or its copper.

**Rationale.** SRC-16#p26 and SRC-19#p25 describe the one action. One file per side (SRC-16#p26) replaces the file per bit of SRC-21#p14 on machines that can change bits during a job. On a machine whose profile is incomplete, the job can be planned and simulated, but not posted. No machine is marked for boards until the space marks one, so HackCAD asks. As built (#125), the mark is set in Machine setup, and a copy of a machine does not take it over. The operations are made again when the member clicks Update job; until then the job is out of date, can be simulated and looked at, and is not posted. Until a review (#125), an update kept a pin that the larger board had grown over, and a typed depth that no longer went through a thicker board. A pin that is typed into the part of an ordinary job stays allowed (R-CAM-017); a pin in the waste of an opening does not stand in the board.

**Verification.** GoogleTest with both boards and a test profile that is Ready; Qt Test for the link. The handheld's double-sided board goes from one click to two clean setups.

---

### R-CAM-039 — Touching nets block posting

**Requires:** R-CAM-038, R-CAM-023

**Requirement.** A board on which traces of different nets touch, or break their clearance, would be milled with a fault. The job can be looked at, but not posted.

- The toolpath engine must ask the board model for the board's copper conflicts whenever a job made from a board is posted.
- The G-code post must refuse to post any setup of the job while a conflict exists, naming the two nets and the place of each one.
- The G-code post must refuse to post when the conflicts cannot be worked out, and must not take that as "no conflict".
- The app window must open the board at the conflict when its reason is clicked.

**Rationale.** UF-103 blocks CAM posting until the board is clear (SRC-15#p32). Conflicts are found by the electronics side; CAM only obeys the result and, in doubt, refuses.

**Verification.** GoogleTest with boards that have none, one and two conflicts, and a check that fails; Qt Test for the button. The night light with SDA over 5V cannot be posted until the overlap is fixed.

---

### R-CAM-040 — One place from which a depth counts

**Requires:** R-CAM-002, R-CAM-003, R-CAM-010, R-CAM-015

**Requirement.** A depth has one starting place, the top of the blank as it lies on the machine in that setup. It is the same for the number in the panel, the number that a member types, the list of paths and the messages.

- The panel must name the place below the number, and say how deep the cut is in the part when the blank is thicker than the part.
- Typing the number that is shown must change nothing, in millimetres and in inches, although the display rounds.
- The project must keep the depth below the top of the part. A project made before keeps every cut as deep as it was, and a pocket stays as deep in the part when its blank gets thicker.
- A depth that does not reach the part, goes deeper than the hole, or differs from what a screw head or the width of a line asks for must be refused with the reason.
- A setup must start from the blank as the setups before it leave it. When facing in setup A takes 3 mm off a blank of 18 mm, setup B counts on 15 mm. It must count the same when two pockets clear that face together, in one setup or in two.
- The program cannot know what was really cut. It must say what it assumes: what has to be cut first and how thick the blank is then.
- Where cuts have different depths, the highest wood that is left must count, because the blank lies on it when it is turned over.
- When only a narrow rest stands higher, when the part was cut loose from a higher frame, or when a cut has no bit or no path yet, the program cannot tell how thick the blank is where it lies. It must say so, name both thicknesses and ask to measure. It must then count on the safe one: the thin one with the zero on top, the thick one with the zero at the underside.
- It must say when the zero of a setup lay on wood that is gone by then, and when a facing takes the tabs off that hold a part.

**Rationale.** The top of the blank can be measured before anything is cut, with a caliper or the touch plate, and most setups have their zero there. The top of the part lies inside the wood until the blank is faced. A facing is as deep as what it takes off, which would be 0 or less from the top of the part. In a setup from below, the side that lies up is the top. A setup before may have made the blank thinner. Without knowing that, a cut from the other side with its zero on top went deeper than planned by what was faced off, into the table. A side of the blank ends elsewhere only when nothing of it stands up to the old height any more, no matter how many cuts it took. A pocket beside standing wood does not change where the blank ends. A rest at one edge does, or does not, for it may break off or let the blank lie at a slant, so a guess there could send a bit into the table. How deep a bit reaches counts from the blank as well. The part stays the reference for what is kept, because a pocket belongs to the part and not to the board that was bought.

**Verification.** GoogleTest with random parts, blanks, setups, kinds of cut and units, which types each shown number back. A second test sweeps the bit through a model of the blank over all setups, with random parts, blanks, zeros, flips, orders and cuts that overlap or clear a face only together; Qt Test for the panel.

## Revision history

| Version | Date | Change |
|---|---|---|
| 0.21.4 | 2026-12-30 | as built (#91): the tool library, the choice of a bit and its numbers without toolpaths. The starter set holds bits whose makers publish sizes and speeds, says where each number comes from and never counts as owned; a bit is added, changed and removed in the library of the space or of the member. Typed needs stand in for the shapes until #92; one material per job; Gentle, Normal and Fast from the published chip load within the limits of the machine, never deeper than published; no number where none is published; nobody has cut with them. A missing bit is named with what each other bit changes; tool numbers can be renumbered. Screens SCR-CAM-01, 02, 06 and the settings page as they are; as built (#91): the panel says by how many percent Fast, or a typed feed, lies above the published feed and names that feed; nothing is said when the machine holds it at or below; as built (#91): a circuit board is a material of its own without numbers of the starter set, and neither it nor a bought part goes by the stock of the project; as built (#90): jobs with the machine by ID and name, the body that is cut and one zero read in each setup; the setup list in the properties panel with buttons for the job; the sources of the Shapeoko's values, and what is still to be compared with the machine; audit (#402): test case for keeping the last setup |
| 0.3.0 | 2026-12-14 | The Genmitsu is out of scope until its controller exists (SRC-32); TC-2 no longer cites the removed clause C7 (SRC-32) |
| 0.2.0 | 2026-12-14 | Page created |
| 0.3.0 | 2026-12-14 | The Genmitsu is out of scope until its controller exists (SRC-32); TC-2 no longer cites the removed clause C7 (SRC-32) |
| 0.2.0 | 2026-12-14 | Page created |
