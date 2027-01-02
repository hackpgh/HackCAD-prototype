---
title: "Requirements: Mechanisms and motion"
spec_version: 0.2.0
status: draft
updated: 2026-12-14
page_id: REQ.MOT
---

# Requirements: Mechanisms and motion

### R-MOT-001 — Links between joints

**Requires:** R-ASM-005

**Requirement.** A link ties the movement of one joint to another by a fixed ratio: turns to turns, or turns to travel.

- The motion engine must offer these links: gear pair (revolute to revolute), belt (revolute to slider, or revolute to revolute), lead screw (revolute to slider or cylindrical) and rack and pinion (revolute to slider).
- The motion engine must keep the linked movements at their ratio within 0.001 mm or 0.001 degrees in both directions, whichever side is moved.
- The motion engine must work out the ratio from teeth for gears, teeth x pitch for belts, pitch x starts for screws, and pi x module x teeth for racks, with the sizes that the parts state until the member types others.
- The motion engine must stop all linked movements when any of them reaches its limit.
- The motion engine must refuse a link that would drive a joint that another link already drives, or that would close a loop with a different ratio, naming the other link.
- The motion engine must let several lead screws be driven together as one movement, and must let a link's direction be reversed.
- The motion engine must work out steps per mm and steps per degree from the motor's steps per turn (200 by default), the microstepping (1/16 by default) and the ratio, shown to 2 decimals.
- The motion engine must keep a link that has lost one of its joints, marked as incomplete, without moving anything by it, and must remove a link of which no joint is left.
- The motion engine must count the turns of a joint on past a full turn, so that a linked part does not jump at 360 degrees.
- The motion engine must leave the parts where they are when the sizes or the direction of a link change.

**Rationale.** The four links are from SRC-15#p17 and SRC-18#p27. The numbers for firmware must come from the same ratio that moves the model. The motor defaults match the tutorials' values of 80, 26.67 and 400.

**Verification.** GoogleTest with values worked out by hand. Turning either screw moves the gantry 8 mm per turn and stops at the slider's limit.

---

### R-MOT-002 — Drive a joint with a motor

**Requires:** R-MOT-001

**Requirement.** A driven joint is the input of a mechanism. Its speed comes from the motor part, and it can be turned by hand.

- The motion engine must let a motor, or any revolute, slider or cylindrical joint, be driven at a constant speed: the typed one, else the one that the motor part states, else 60 rpm or 10 mm/s.
- The motion engine must refuse a speed that is not a finite number, and must treat a negative speed as the other direction.
- The motion engine must let the driven joint be moved to a typed value or with a handle, moving everything that is linked to it.
- The motion engine must refuse a second drive on joints that are already linked to a driven one, naming the first drive.
- The motion engine must report the joint value at which the mechanism cannot move further.
- The motion engine must run a driven joint until the member stops it or the mechanism cannot move further, and must keep a whole run as one step of Undo.
- The motion engine must place the parts of a run by the time that has passed alone, so that the same steps of time give the same positions.

**Rationale.** The motor joint "makes the crank the input, so you can run the mechanism instead of dragging it" (SRC-24#p16).

**Verification.** GoogleTest with the toaster's linkage. The toaster's motor joint runs at 60 rpm without a typed number.

---

### R-MOT-003 — Gear pair from a ratio and a tooth size

**Requires:** R-MOT-001

**Requirement.** The member gives a ratio and Fine, Medium or Coarse. HackCAD finds whole tooth counts that mesh, and always offers a way on when the wish does not fit.

- The motion engine must use module 0.8 for Fine, 1.0 for Medium and 1.5 for Coarse, with a pressure angle of 20 degrees, and must take the backlash from the printer profile's running clearance.
- The motion engine must, when the distance is free, use the smallest pinion of 20 teeth or more that gives a whole number of teeth for the large gear, and when no pinion of up to 60 teeth does, the smallest one whose ratio is within 0.005 of it or else the nearest, and say both ratios.
- The motion engine must set the distance between centres to module x (teeth 1 + teeth 2) / 2.
- The motion engine must, when the distance is fixed by two shafts, use the tooth counts that meet both the distance and the ratio, and otherwise offer the two nearest ratios at this tooth size and every other tooth size that fits, without changing anything by itself.
- The motion engine must refuse a gear with fewer than 12 or more than 200 teeth, and a ratio that is not between 1 : 1 and 10 : 1 for one pair.
- The motion engine must let module, pressure angle (14.5 to 25 degrees), backlash and tooth counts be changed under More, and must keep both gears at the same module and pressure angle.
- The app window must keep the distance between centres fixed while the pinion is dragged around the large gear with the gear panel open.

**Rationale.** Ratio first, engineering terms later (UF-12). The 12 teeth are the printable minimum in SRC-27#p14. **Assumed:** the modules for Fine and Coarse, the 20-tooth start, the largest ratio and the 200 teeth.

**Verification.** GoogleTest with a table of ratios and distances. 3 : 1 at Medium gives 20 and 60 teeth, 40 mm apart.

---

### R-MOT-004 — Gear geometry, joints made with it, and mesh check

**Requires:** R-MOT-003

**Requirement.** The two gears are real bodies with involute teeth. Their joints and their link are made in the same step, and the mesh can be checked over a full turn.

- The motion engine must make involute spur gears with an outer diameter of module x (teeth + 2) and a root clearance of 0.25 x module, with flanks within 0.01 mm of the true curve.
- The motion engine must thin the teeth by the backlash, shared equally between both gears.
- The motion engine must add both bodies, both revolute joints and the gear link in one undoable step.
- The motion engine must turn the second gear so that its teeth lie in the gaps of the first.
- The motion engine must check the mesh over one full turn of the larger gear in steps of at most 1/20 of a tooth, and report the angle and depth of the first overlap over 0.01 mm, and any position without contact within the backlash + 0.05 mm.
- The motion engine must mark an earlier mesh check as out of date when a gear, its bore or the distance changes.

**Rationale.** Gears had to be made in Model and linked again in Assembly (UF-10, SRC-27#p25). Generators are built-in feature types, not library scripts (SRC-15#p51). The tolerances are assumed.

**Verification.** GoogleTest measures diameters and flanks, runs the check on good pairs, and spoils a pair on purpose. The pan gears turn without a collision in a full turn, and turning the pinion by 45 degrees turns the table by 15.

---

### R-MOT-005 — Drive this gear

**Requires:** R-MOT-004, R-MOT-002

**Requirement.** A motor is placed under a gear with everything that it needs: the bore for its shaft, a clearance hole, and slots to adjust the mesh.

- The motion engine must place the chosen motor on the side of the host away from the gear, with its shaft on the gear's axis and through the host, and must offer the other side.
- The motion engine must set the gear's bore from the motor's shaft, with its flat where it has one, and the press fit of the printer profile.
- The motion engine must cut a clearance hole for the motor's boss and one slot for each mounting hole, all along the line between the two gears' centres, with 1.5 mm of movement to each side by default.
- The motion engine must add the motor, the bore, the holes and the drive in one undoable step.
- The motion engine must refuse a motor that would hit another part, naming it, or whose shaft does not reach at least half of the gear's width, with the missing length.
- The motion engine must keep the holes on the line between the centres when the gear is moved.

**Rationale.** The motor used to be placed by hand under the pinion (UF-15). Slots let the mesh be adjusted, because printed gears are never perfect (SRC-27#p16). The half width is assumed.

**Verification.** GoogleTest measures the holes' direction and size. Driving the pinion with a NEMA 17 gives four slots of ±1.5 mm that point at the large gear.

---

### R-MOT-006 — Belt drive with real lengths

**Requires:** R-MOT-001

**Requirement.** Three clicks, on the pulley, the idler and the carriage, give a belt of the right length, its clamp, its link and the numbers for the firmware.

- The motion engine must work out the loop length from the pulleys' pitch diameters (teeth x pitch / pi) and positions as straight parts plus arcs, within 0.1 mm, for two or more pulleys.
- The motion engine must, for an open belt, add 5% for clamping and round up to the next 50 mm for the length to buy.
- The motion engine must, for a closed loop, choose the nearest stock length from the library and say how far, and which way, to move the idler, and must refuse a closed loop that needs a longer move than the idler's slot, which the member states, allows.
- The motion engine must, for an open belt, add a belt clamp to the driven part, and the link from the motor to its slider, in the same undoable step.
- The motion engine must report pulleys that are not in one plane within 0.5 mm or not parallel within 0.5 degrees, with the offset.
- The motion engine must report parts that the belt passes through, and must warn when fewer than 6 teeth of the motor pulley, or of a pulley that turns a shaft, are in contact.
- The motion engine must work out everything again when the pulleys move or their teeth change.
- The assembly solver must list the belt on the BOM with the length to buy.

**Rationale.** Two sources describe belts: a closed loop from stock lengths (SRC-16#p17) and an open belt clamped to the carriage (SRC-27#p13); both are kept. With 20-tooth pulleys, the 1,370 mm loop corresponds to 665 mm between centres. The 5% and the rounding to 50 mm are **assumed**: they reproduce the tutorial's 1,450 mm. The other limits are assumed too. The stock lengths are those that shops listed on 2026-12-30; a loop of 240 mm was not among them, so TC-3 brings its own list. The panel asks for one idler; the core takes several. The two screws of the clamp are left to the member. How tight a belt has to be is not worked out.

**Verification.** GoogleTest compares with the exact formula. The camera slider gives 40 mm per turn, a 1,370 mm loop, 1,450 mm to buy and 80 steps per mm.

---

### R-MOT-007 — Snap a motor to a rail end

**Requires:** R-ASM-006

**Requirement.** Instead of typing coordinates, the member drops the motor near the end of a rail and chooses the side on which the belt runs.

- The motion engine must offer the snap when a motor is put down within 20 px of the end of an extrusion or rail.
- The motion engine must offer Belt side Front and Back, and place the shaft upright beside the rail's end on that side.
- The motion engine must set the first offset so that the motor and its pulley are at least 2 mm clear of the rail and of any wheels on it, and must show both offsets as dimensions that can be dragged or typed.
- The motion engine must add the chosen pulley to the shaft, at a height where its belt is level with the idler if one exists.
- The motion engine must keep the motor at its offset from the rail's end when the rail's length changes.

**Rationale.** Members cannot know X -32 and Y 64 before the plate exists (UF-14, SRC-27#p26). The 2 mm and the 20 px are assumed. The offer comes when the motor is released and not while it is dragged. Back is the same side of the rail at both of its ends. Another offset later is set by snapping the motor again.

**Verification.** GoogleTest for positions; Qt Test for the drag. With Belt side Back, the slider's motor stands at X -32, Y 64 relative to the rail's end.

---

### R-MOT-008 — Motion study with plot and scrubber

**Requires:** R-MOT-002

**Requirement.** A study moves the mechanism through one cycle, or through chosen values over time, and plots any joint. The plot and the model always show the same moment.

- The motion engine must run One turn of motor as one full turn of the driven joint at its speed, solved at steps of at most 2 degrees and at most 0.1 s.
- The motion engine must plot any joint's value with its lowest, highest and range, in degrees or in the project's length unit.
- The app window must move the model to the scrubber's moment within 33 ms, and the plot's cursor with it, in both directions.
- The motion engine must store studies with the project as what was asked, without their results, and must mark a result out of date when a parameter, a joint or a part that it depends on changes.
- The motion engine must run the study again on request, and must show the curve of the last run that differs in a dashed line beside the new one, until the project is closed.
- The motion engine must stop at the last valid position and report the joint value when the mechanism cannot go on, and must not draw a curve past that position.
- The motion engine must let free joints be dragged outside a study with all linked parts following.
- The app window must tell several curves apart by line style and a label as well as colour, and must play in steps when the system asks for reduced motion.

**Rationale.** A result is never stored, so a project that is opened again cannot show one that is out of date as if it were true. The values are the toaster's (SRC-24#p18) and follow from the geometry: 42.6 and 51.0 degrees. The steps in time match the collision check of SRC-27#p22. The 2 degrees and 33 ms are assumed.

**Verification.** GoogleTest compares with the exact geometry; Qt Test for the scrubber. The flap reads 43 degrees with an 18 mm rocker and 51 degrees with 15 mm.

---

### R-MOT-009 — Collisions and tight clearances during motion

**Requires:** R-MOT-008, R-ASM-009

**Requirement.** While a study runs, parts are checked against each other, and against reference bodies such as a camera. A hit stops the playback, and a near miss is reported.

- The motion engine must check for collisions at least every 0.1 s of the study and at least every 2 mm of movement of any part, and must narrow the first contact down to 0.1 mm or 0.1 degrees.
- The motion engine must stop playback at the first contact and report both parts, the time and the joint values.
- The motion engine must include reference bodies unless the member turns them off, and must leave out pairs that a joint connects, that gears, a rack or a lead screw let work on each other, or that an intended fit holds in contact, and must say that parts connected by a joint are not compared.
- The motion engine must list a pair that shares volume before anything moves, and say that it is not followed.
- The motion engine must report each pair of parts that are not joined and come closer than 20 mm at the end of a joint's travel, or closer than 1 mm at any time, with the distance and the moment.
- The motion engine must check all of the study's time even after the first contact when the member asks for the complete list.
- The motion engine must report "not checked", and not "no collisions", when the check was cancelled or failed, or for a part that could not be checked.

**Rationale.** The check every 0.1 s is from SRC-27#p22. On its own it could step over a thin part at high speed, so a limit on distance is added. The 20 mm, which makes the 12 mm of the tutorial a warning, the 1 mm and the 2 mm are assumed.

**Verification.** GoogleTest with parts placed to collide, to pass by, and to be thin. The slider reports no collisions, and the camera 12 mm from the idler end at full travel.

---

### R-MOT-010 — Test full travel and Press buttons

**Requires:** R-MOT-009

**Requirement.** Two ready-made studies replace keyframes: one runs every joint to its limits, the other presses every button.

- The motion engine must run each free joint with limits from its lowest to its highest limit and back, one after another with the others at rest, and then all together.
- The motion engine must run a revolute joint without limits through one full turn, and must leave out a slider without limits and say so.
- The motion engine must run joints tied by a link once, through their driver.
- The motion engine must bring every joint back to where it was when the study ends or is stopped.
- The motion engine must check each button cap that lies over a switch by moving it by the switch's travel, and report "reaches the switch", "does not reach" with the missing distance, or "binds" with the part that it hits.
- The motion engine must say "not checked" of a switch whose travel nobody stated, that is a shape without a button, or that has no cap within 10 mm over its button.

**Rationale.** Keyframes are unfamiliar to most members (UF-19). Interference at rest does not show a button that binds when it is pressed (UF-65). Caps move along the switch's own axis; its travel comes from the library part. The 10 mm are our own.

**Verification.** GoogleTest with the slider and a case with three buttons. The slide runs from 0 to 500 and the pan from -45° to 45°, and then both together.

---

### R-MOT-011 — Linkage sketch with a live check

**Requires:** R-MOT-008

**Requirement.** Two fixed pivots and four lengths make a four-bar linkage. One line of text says what it will do.

- The motion engine must make a linkage from two picked pivots with crank, coupler, rocker and ground lengths, each a dimension that accepts parameters, with ground following the pivots.
- The motion engine must name the type by comparing the shortest plus the longest length with the other two: crank-rocker, double crank, double rocker (one link turns fully between them) or triple rocker, and change point when they are equal within 0.01 mm.
- The motion engine must say whether the crank turns fully, and the rocker's swing to a whole degree, or the crank's range when it does not turn fully.
- The motion engine must say that the bars cannot meet when the longest is longer than the other three together, and must refuse a length that is not greater than zero.
- The app window must update the line within 100 ms of each key press, and must keep the last valid sketch while a value is incomplete.
- The app window must let the crank be turned in the sketch.

**Rationale.** Members do not know which lengths make a linkage work (UF-73). The rule is Grashof's. At a change point the linkage can flip over, so it gets a warning of its own.

**Verification.** GoogleTest with a table of lengths; Qt Test for typing. 6, 30, 18 and 28 mm read "Crank-rocker · crank turns fully · rocker swings 43°".

---

### R-MOT-012 — Suggest lengths and Make links

**Requires:** R-MOT-011

**Requirement.** From the swing that the member wants, HackCAD proposes a rocker. From the finished sketch it makes bars that can be printed and that pass over each other.

- The motion engine must propose, for a wanted swing from 5 to 120 degrees, a rocker length to 0.5 mm with the crank, coupler and ground kept, whose swing is within 1 degree of the wish and whose crank turns fully.
- The motion engine must say so when no such rocker exists, and then propose a crank length by the same rule, or the nearest swing that is possible.
- The motion engine must not change a length until the member accepts the proposal, and must change the parameter on acceptance where the length comes from one.
- The motion engine must make one body for each moving bar, with round ends, the given thickness and width, and pin holes at the pivots sized by the pin and the chosen fit.
- The motion engine must, with Stack in layers on, place the bars on separate layers so that they do not touch in any position of the cycle.
- The motion engine must refuse a width less than the pin hole plus 2.4 mm, giving the least width.
- The motion engine must keep the bars linked to the sketch, and give them the print process.

**Rationale.** The tutorial finds 51 degrees by changing rocker_l to 15 (SRC-24#p18). The bar values are from SRC-24#p15. The 0.5 mm step and the 1.2 mm wall on each side are assumed.

**Verification.** GoogleTest works the swing out again from the proposal and checks the bars over one turn. A wish of 51 degrees proposes a 15 mm rocker, and the toaster's bars are three separate bodies.

---

### R-MOT-013 — Mirror a mechanism

**Requires:** R-MOT-002, R-ASM-004

**Requirement.** One action copies a working side to the other side, with its bodies, joints, links and drive, and ties both to the same motor.

- The motion engine must mirror every body, joint, limit, link and drive of the selected mechanism about the chosen plane, in one undoable step.
- The motion engine must keep the copy linked, so that a change to the first side changes the second.
- The motion engine must, with Shared input on, which is the default, join the copied crank to the same driven shaft and make no second motor.
- The motion engine must turn Shared input off with a reason when the shaft does not reach the mirrored crank, and then make a drive of its own that runs in step.
- The motion engine must turn the direction of movement so that both sides move as mirror images.
- The motion engine must warn when a selected mechanism has a joint to a part that is not selected and not on the mirror plane, naming the joint.

**Rationale.** Mirroring parts and joints by hand is easy to get half right (UF-74). The N20 motor has a shaft on both sides (SRC-24#p17).

**Verification.** GoogleTest compares both sides over one turn. Both wings go up together on one motor.

---

### R-MOT-014 — Cam, bevel and worm generators

**Requires:** R-MOT-004

**Requirement.** Three more ways to turn one movement into another, made in the same way as a gear pair: bodies, joints and link together.

- The motion engine must make a plate cam from its base radius, lift, and rise, dwell and fall angles, with a smooth rise and fall (cycloidal), and a follower on a slider.
- The motion engine must refuse a cam whose angles do not add up to 360 degrees, or whose shape would undercut its follower's roller, naming the place.
- The motion engine must make a bevel pair at 90 degrees from a ratio and a tooth size, with the tips of both cones meeting.
- The motion engine must make a worm pair from the ratio and the worm's starts, with the ratio equal to wheel teeth / starts.
- The motion engine must mark a worm pair as one that the wheel cannot drive when the worm's lead angle is below 5 degrees, and must not let the wheel of such a pair be dragged.
- The motion engine must create the joints and the link of each generator in the same undoable step, and apply the mesh check to bevel and worm pairs.

**Rationale.** MX-6 names cams, bevel and worm gears among the mechanisms (SRC-15#p21). The sources give no details; the cycloidal curve, the 90 degree axes and the 5 degrees are **assumed**.

**Verification.** GoogleTest measures movement over one turn. Each pair turns at its ratio, and the follower rises by exactly the lift.

---

### R-MOT-015 — Moving weight against the spring range

**Requires:** R-ASM-004

**Requirement.** The weight of everything that moves with the mechanism is compared with the range that its maker states, and the result is said in words.

- The motion engine must work out the moving weight as volume x density over the moving part and everything fixed to it, without reference bodies, within 1%. Where a material has a range of densities, it keeps the lowest and the highest weight. A weight that the member typed for a part counts instead, until the shape of that part changes.
- The motion engine must show green when the weight is within the range including its ends, amber when it is below the range but at least half of its lower end, and red when it is above the range or less than half of its lower end.
- The motion engine must give a colour only when it is sure: all of the lifted weight is known, no bought part among it is only shown as a reference, every weight that it may have gives the same result, each mechanism is held by the frame, and nothing that is lifted rests on something else.
- The motion engine must compare the weight with the range only when as many mechanisms are used as the range is stated for, or a whole multiple of that. Otherwise it says how many are used and for how many the range is stated.
- The motion engine must state the effect: below the range, "would rise a little on its own"; far below, "would spring up by itself"; above, "may fall when you let go".
- The motion engine must say which parts were counted and which references were left out, that the weight is calculated, and that what will stand on the part is not counted.
- The motion engine must suggest, when the result is not green, the library mechanism of the same kind whose range includes the weight and has its middle nearest to it, or say which range to look for when there is none. A mechanism with made-up figures is called an example.
- The motion engine must update the result within 200 ms of a rebuild while the dialog is open, must show no colour and no weight until then, and must warn in the Joints list for every mechanism in use whose result is not green, also after the dialog was closed.
- The motion engine must report "weight unknown", without a colour, when any moving part has no material or no density, and name that part.
- The motion engine must replace the mechanism by the suggestion with one click, keeping its joints where the mounting pattern is the same, and otherwise leaving the new one in the old place without joints and asking to place and join it.

**Rationale.** UF-47 asks for the live check, and SRC-26#p13 gives the numbers and wording. **Assumed:** the limits of amber and red; a panel that is too heavy is red because it can fall on someone. A weight worked out without one part's material would look right and be wrong, and so would a range for a pair that is used for one. No maker's sheet with a weight range could be confirmed on 2027-01-01, so the two mechanisms of the library, 14 to 22 lb and 8 to 14 lb for a pair, have the figures of SRC-26 and are marked as examples in the library, in the panel and here; a member needs the range of their own maker. The densities are averages from the sources that the implementation page names; a single board can differ. A mechanism is one rigid part: that the panel follows its arms is not part of this check.

**Verification.** GoogleTest with weights at and around each limit, and with parts that are unknown, loose or only references; Qt Test for the wording. 10.2 lb on a 14 to 22 lb mechanism shows amber and suggests the light-duty mechanism.

## Revision history

| Version | Date | Change |
|---|---|---|
| 0.2.0 | 2026-12-14 | Page created |
