---
title: "Two-Axis Camera Slider"
---
# Tutorial: Two-Axis Camera Slider

*Dec 7, 2026 · Brian Bogovich*

!!! info "Written during UX design"
    This tutorial was written during UX design, before the app existed. It describes the intended behaviour of HackCAD, and screens may differ from the finished app.

[Original tutorial (PDF)](https://github.com/hackpgh/HackCAD-prototype/blob/main/designdocs/HackCAD%20Tutorial%20Two-Axis%20Camera%20Slider.pdf){ target=_blank }

## What you'll build

A two-axis motorised camera slider. A carriage rides a 600 mm aluminium rail on V-wheels, pulled by a GT2 belt from a stepper at one end (the slide axis). On the carriage, a second stepper turns a 20-tooth pinion that drives a 60-tooth gear under the camera table (the pan axis, 3 : 1). An ESP32 with two TMC2209 drivers runs both motors from a small printed box.

You start from a blank project. The tutorial shows how HackCAD handles a project with many parts that move:

- Parameters: the whole slider follows one number, travel.
- Sketching on any face: the rail's end, a motor's top, a gear's face.
- Fitted parts: a socket that slides over the rail, a bearing pressed into a gear, slots that adjust gear mesh.
- Mechanisms: a slider joint, a belt drive and a gear pair, with the steps per mm and per degree worked out for you.
- Electronics without a custom board: modules on a printed plate, wiring with real cable lengths, and a cable chain for the moving motor.
- Making it: print plates grouped by material, a cut list for the rail, and a BOM.

| Item | Detail |
|---|---|
| Project type | 3D print, with the Motion and Electronics tool sets |
| Time | About 2 hours in HackCAD; 2 evenings to print and build |
| You'll print | End plates (2), carriage, pan table with gear, pinion, electronics box and lid |
| You'll cut | One 2040 V-slot extrusion, 600 mm |
| You'll buy | 2 × NEMA 17, GT2 pulley and idler, belt, 4 V-wheel kits, 608 bearing, 1/4-20 insert, ESP32, 2 × TMC2209, buck converter, microswitch, cable chain |
| Before this | Step 1 of any tutorial: know the Model tree, toolbar and right panel |

## How to read each step

Each step has a screenshot of the whole HackCAD window. Orange numbered callouts are what you do, in order. Blue is HackCAD showing you a selection, a preview or a value. Below each picture, the numbered list repeats the actions, Why says what the step is for, and What happens says what changes in your model.

## Part 1 · Project, parameters and rail

### Step 1 · Create a 3D print project with Motion and Electronics

![Step 1: Create a 3D print project with Motion and Electronics](img/camera-slider/step-01.jpg)

1. Click 3D print.
2. Under Add tool sets, turn on Motion and Electronics.
3. Type the project name cam-slider.
4. Click Create.

**Why:** most of the slider is printed, so 3D print is the base type: millimetres, and fits taken from your printer profile. Tool sets add what this project also needs: joints, belts and gears from Motion, and modules and wiring from Electronics.

**What happens:** the Model workspace opens empty. The status bar shows the printer whose clearances the model will use.

### Step 2 · Set the parameters

![Step 2: Set the parameters](img/camera-slider/step-02.jpg)

1. Click Parameters on the toolbar.
2. Add travel with the value 500.
3. Add rail_len with the formula travel + 100.
4. Click Done.

**Why:** a parameter is a named number that any dimension can use. The rail, the far end plate, the belt and the motion limits will all come from travel, so a 1 m slider later is one edit.

**What happens:** the table also lists the pulley teeth, the pan ratio and the two fits (fit_slip, fit_press). The fits come from your printer profile, not from you.

### Step 3 · Insert the rail

![Step 3: Insert the rail](img/camera-slider/step-03.jpg)

1. In the Library, click the Motion shelf.
2. Drag 2040 V-slot extrusion onto the origin.
3. In the right panel, type rail_len as the length.

**Why:** library parts are real parts. The extrusion's slots, a motor's holes and a pulley's teeth are all there to snap to, sketch on and fit around.

**What happens:** a 600 mm rail lies along X. It's tagged cut in the tree, so it will appear on the cut list rather than the print plates.

## Part 2 · Motor end and idler end

### Step 4 · Place the slide motor and its pulley

![Step 4: Place the slide motor and its pulley](img/camera-slider/step-04.jpg)

1. Drag NEMA 17 stepper from the Motion shelf into the viewport.
2. Snap it to the rail's left end and choose Belt side: Back. HackCAD places it at X -32, Y 64 with the shaft up; drag the offset dimension if you need to move it.
3. Turn on Add pulley: GT2 20T on shaft.
4. Click Place.

**Why:** the belt will run behind the rail, at Y 64, so it clears the wheels. The motor goes beside the rail's end with its shaft up, and the pulley sets the belt's height.

**What happens:** the motor appears with the pulley already on its shaft. Library motors know where their shaft is, so the pulley snaps on and lines up.

### Step 5 · Sketch the end plate on the rail's end face

![Step 5: Sketch the end plate on the rail's end face](img/camera-slider/step-05.jpg)

1. Click the rail's end face, then Sketch.
2. Click Project, then click the rail's profile.
3. Draw a rectangle around it, 126 wide and 62 tall, standing on the table.
4. Round the two top corners to R8.

**Why:** the end plate starts where the rail stops, so you sketch straight on the rail's end. There's no plane to set up. Projecting copies the rail's profile into the sketch and keeps it linked: swap in a different extrusion later and the plate's socket follows.

**What happens:** the sketch shows the projected profile in dashed blue and the motor behind it in grey. The status bar says Fully defined: every line has a size or a position.

### Step 6 · Extrude the plate with a socket for the rail

![Step 6: Extrude the plate with a socket for the rail](img/camera-slider/step-06.jpg)

1. Click Extrude (E).
2. Type 8 and pull outward, away from the rail.
3. Under Socket, click the rail and type 10 for the depth.
4. Leave Fit on fit_slip. Name the body Motor end plate.

**Why:** a socket is a pocket shaped like the part it holds. Its fit adds the gap your printer needs, so the printed plate slides onto the rail by hand: tight enough to hold, loose enough to fit without sanding.

**What happens:** an 8 mm plate appears with a 10 mm deep socket on its inside face, 0.2 mm bigger than the rail all round. The socket outline shows in yellow where the rail enters.

### Step 7 · Sketch the motor shelf on the motor's top face

![Step 7: Sketch the motor shelf on the motor's top face](img/camera-slider/step-07.jpg)

1. Click the motor's top face, then Sketch.
2. Click Project, then click the motor's boss and its four holes.
3. Draw the shelf outline from the motor out to the end plate.
4. Click Finish sketch, then Extrude 4 mm with Join.

**Why:** you can sketch on any face, even a library part's. The motor's own holes become the shelf's holes, so they line up by design. Join merges the shelf into the end plate, so they print as one part.

**What happens:** the end plate gets a shelf with a Ø22 clearance hole for the motor's boss and four M3 holes on the 31 mm square pattern.

### Step 8 · Mirror the plate to the idler end

![Step 8: Mirror the plate to the idler end](img/camera-slider/step-08.jpg)

1. Click Mirror, then click the end plate.
2. Set the mirror plane to the Rail mid-plane.
3. Right-click the copy ▸ Make this an idler end and set the tension slot to 10 long.
4. Add a GT2 idler in the slot.

**Why:** the two ends are the same plate facing opposite ways. The mirror stays linked, so a change to the motor end appears at the idler end too, and the idler end moves when rail_len changes. The slot lets the idler slide back to tighten the belt.

**What happens:** an Idler end plate appears at the far end of the rail with its own socket and a slotted shelf holding the idler.

## Part 3 · Carriage, wheels and belt

### Step 9 · Sketch and extrude the carriage

![Step 9: Sketch and extrude the carriage](img/camera-slider/step-09.jpg)

1. Click the rail's top face, then Sketch. Draw a rectangle 110 long and 115 deep, centred on the rail, and finish the sketch.
2. Click Extrude. Set Start to an offset of 2 mm from the face.
3. Type 6 for the distance and name the body Carriage.

**Why:** sketching on the rail's top puts the carriage exactly over it. The 2 mm offset is the gap the wheel bolts need. The carriage is deeper toward the front to leave room for the pan motor in Part 4.

**What happens:** a 6 mm plate floats 2 mm above the rail. It's a separate body, so it prints, lists on the BOM and moves on its own.

### Step 10 · Add four V-wheels with a pattern

![Step 10: Add four V-wheels with a pattern](img/camera-slider/step-10.jpg)

1. Drag V-wheel kit from the Motion shelf onto one of the rail's side slots.
2. Click Pattern: 2 along × 2 across, 80 apart along the rail.
3. Check Holes in: Carriage.

**Why:** Rides on sets each wheel into the V of the slot, so you never position wheels by hand. The kit includes eccentric spacers for one side, which you turn to take up slack so the carriage doesn't rock.

**What happens:** four wheels grip the rail, two on each side, and four M5 holes are cut through the carriage above them.

### Step 11 · Make the carriage slide

![Step 11: Make the carriage slide](img/camera-slider/step-11.jpg)

1. Click the Assembly tab.
2. Click Joint, choose Slider, then click the carriage and the rail.
3. Set Limits from 0 to travel.
4. Drag the carriage along the rail to test it.

**Why:** a joint says how a part may move. Until now the carriage was fixed in space; now it can only slide along the rail, and it stops at the limits.

**What happens:** the carriage follows your mouse along the rail, the wheels turn as it moves, and it stops at 0 and 500. The joint appears in the Assembly tree with a joint chip.

### Step 12 · Add the belt drive

![Step 12: Add the belt drive](img/camera-slider/step-12.jpg)

1. Click Belt drive.
2. Click the motor's pulley, then the idler.
3. Click the carriage where the belt should clamp.
4. Check Ratio: 40 mm per motor turn.

**Why:** a belt drive links the motor to the slider joint. HackCAD sizes the belt from the real pulley positions, adds a clamp block on the back of the carriage, and works out the ratio: 20 teeth × 2 mm pitch = 40 mm per turn.

**What happens:** the top view shows the belt loop and its length: 1,370 mm, so the BOM orders 1,450 mm of open belt to cut. The panel shows the number your firmware needs: 80 steps per mm at 1/16 microstepping.

## Part 4 · Pan stage with interlocking gears

### Step 13 · Create the gear pair

![Step 13: Create the gear pair](img/camera-slider/step-13.jpg)

1. Click Gear, then Pair.
2. Set Ratio to 3 : 1 and Tooth size to Medium. HackCAD picks 20 and 60 teeth at module 1, above the printable minimum of 12 teeth.
3. Under Place on, click the carriage's top face.
4. Check where the teeth meet: no gap and no overlap.

**Why:** two gears only mesh if their teeth match: the same module (tooth size) and pressure angle. HackCAD sets the distance between their centres so they mesh, here (20 + 60) × 1 ÷ 2 = 40 mm. Backlash, the small play between teeth, comes from your printer so printed teeth don't bind. Module, pressure angle and backlash are under More; hover any of them for a one-line explanation.

**What happens:** two gears appear on the carriage, locked 40 mm apart. You can drag the pinion around the big gear to choose where the motor goes; the distance stays at 40. Both gears' revolute joints and their 3 : 1 link are made at the same time; step 17 checks them.

### Step 14 · Fit the gear onto a bearing

![Step 14: Fit the gear onto a bearing](img/camera-slider/step-14.jpg)

1. Drag a 608 bearing from the Hardware shelf onto the post on the carriage.
2. Click Test fit, then select the gear's bore.
3. Set Fit to fit_press.
4. Click Test fit in the panel to print a ring first.

**Why:** Fit sizes a hole from the part that goes in it. The bearing is pressed into the gear and onto a printed post, so the gear turns on the bearing, not on plastic. Test fit prints a thin ring with the same bore, so you can check the press before printing the big gear.

**What happens:** the gear's bore becomes Ø21.95: the bearing's 22 mm less the press allowance. The post shrinks to suit the bearing's 8 mm bore the same way.

### Step 15 · Mount the pan motor with adjustment slots

![Step 15: Mount the pan motor with adjustment slots](img/camera-slider/step-15.jpg)

1. Right-click the pinion ▸ Drive this gear ▸ NEMA 17. HackCAD puts the motor under the carriage, below the pinion.
2. Check the four Slot holes it adds for the motor, lined up with the mesh line.
3. Set the slot length to ±1.5.
4. Check the pinion's bore: 5 mm D shaft, set from the motor.

**Why:** printed gears are never perfect. Slots let you slide the motor toward the gear to take up backlash before tightening the screws. HackCAD lines the slots up with the mesh line so they point at the gear. The D-shaped bore grips the flat on the motor shaft.

**What happens:** the carriage gets four slots and a clearance hole for the motor's boss. The motor's shaft comes up through the carriage into the pinion.

### Step 16 · Build the camera table on the gear

![Step 16: Build the camera table on the gear](img/camera-slider/step-16.jpg)

1. Sketch a Ø66 circle on the gear's top face, then Extrude 6 mm with Join.
2. Click Fillet and round the table's rim by 2 mm.
3. Insert a 1/4-20 heat-set insert at the centre.

**Why:** joining the table to the gear makes one part that turns as one and prints flat on its face. The rounded rim feels finished and won't chip. The insert gives the table a standard camera thread; its hole is sized by the library part for pressing in with a soldering iron.

**What happens:** the gear becomes the Pan table, with a camera thread at its centre. The guided steps in the right panel tick off as you go.

### Step 17 · Make the table turn and check the mesh

![Step 17: Make the table turn and check the mesh](img/camera-slider/step-17.jpg)

1. Click the Assembly tab. The gear pair from step 13 already has its revolute joints and its 3 : 1 link.
2. Click the Gear pair link in the Joints list to check it: pinion to table, 3 : 1.
3. Drag the pinion: the table turns a third as far.
4. Click Check mesh.

**Why:** the gear link turns the 3 : 1 ratio into motion: turn the pinion 45° and the table turns 15°. The grey camera envelope is a reference body: it checks that a camera clears everything but is never printed.

**What happens:** the mesh check runs a full turn and finds no tooth collisions. The panel shows the second firmware number: 26.67 steps per degree for the pan axis.

## Part 5 · Electronics

### Step 18 · Place the modules on a mounting plate

![Step 18: Place the modules on a mounting plate](img/camera-slider/step-18.jpg)

1. In the tool-set switcher at the left of the toolbar, click Electronics. From the Electronics shelf, drag the ESP32 DevKit, two TMC2209 drivers and the buck converter into the viewport.
2. Click Mounting plate.
3. Check that the standoffs sit under each module's holes.

**Why:** this project uses ready-made modules instead of a custom board. Modules are library parts with their real mounting holes, so the plate gets standoffs in the right places without measuring.

**What happens:** a 74 × 66 mm printed plate appears with 16 standoffs for heat-set inserts. Modules push apart to keep 2 mm between them.

### Step 19 · Wire the motors and the limit switch

![Step 19: Wire the motors and the limit switch](img/camera-slider/step-19.jpg)

1. From the Hardware shelf, drop a Microswitch on the idler end of the rail.
2. Click Wiring ▸ Preset ▸ 2-axis stepper controller: the motors, drivers and ESP32 pins are wired in one step. Then click the switch and the ESP32 pin it uses.
3. When HackCAD asks how the pan motor's cable travels, type its thickness and the smallest bend from its data sheet, then choose Cable chain.

**Why:** the pan motor rides on the carriage, so its cable moves with it. A cable chain carries the cable and stops it snagging or bending too tightly. The limit switch tells the slide where home is when it starts up.

**What happens:** each connection gets a route and a length, with 10% spare added on the BOM. The cable chain is sized from the travel and the smallest bend of the cable. Compare its radius with the chain you buy.

### Step 20 · Wrap the plate in an enclosure

![Step 20: Wrap the plate in an enclosure](img/camera-slider/step-20.jpg)

1. Click Enclosure, then click the mounting plate.
2. Check the openings for USB and the 12 V jack.
3. Check the vents over the drivers.
4. Set Lid to Snap fit.

**Why:** the openings come from the modules' own ports, so the USB and power holes line up. TMC2209 drivers get warm under load, so the vents go over them. A snap-fit lid uses your printer's fit, so it clicks shut without screws.

**What happens:** a 78 × 70 × 34 mm box and lid appear beside the motor end, with screw holes to mount the box on the end plate.

## Part 6 · Check, print and build

### Step 21 · Run a motion study

![Step 21: Run a motion study](img/camera-slider/step-21.jpg)

1. In the Assembly tab, click Motion.
2. Click Test full travel: the slide runs from 0 to 500 and the pan from −45° to 45°, each to both limits, then both together.
3. Click Play.

**Why:** each joint worked on its own; a motion study moves both together, the way a real camera move does. HackCAD looks for collisions along the whole way, including the camera envelope. How far the cable chain bends is not checked: compare its radius with the data sheet.

**What happens:** the slider plays the move. The panel reports no collisions, and warns that at full travel the camera is 12 mm from the idler end. A different camera may need a shorter travel.

### Step 22 · Lay out the print plates

![Step 22: Lay out the print plates](img/camera-slider/step-22.jpg)

1. Click Printer and choose your printer, here the Prusa MK4.
2. Check the plates: HackCAD groups the parts by material.
3. Check that the gears lie flat.

**Why:** stiff parts (end plates, carriage, box) print in PETG; gears print in PLA, which holds a crisper tooth. Gears print flat so each tooth is drawn by the nozzle in one piece rather than built from stacked layers that can split. End plates stand on their bottom edge so the rail socket needs no support.

**What happens:** eight printed bodies fit on three plates. Export 3MF sends them to PrusaSlicer or Bambu Studio with the filament for each plate.

### Step 23 · Finish: BOM, cut list and firmware config

![Step 23: Finish: BOM, cut list and firmware config](img/camera-slider/step-23.jpg)

1. Look over the finished slider in the Assembly tab.
2. Click Print BOM.
3. Click Export config and choose the firmware: FluidNC.

**Why:** the BOM groups everything by how you get it: print, cut or buy. The config file carries the numbers the model worked out (steps per mm, steps per degree, travel limits and pins) so the firmware matches the hardware.

**What happens:** you get a one-page BOM with the 600 mm rail on the cut list, and a config file for the ESP32 firmware. Change travel and print the BOM again to build a longer slider.

## Usability review

The geometry steps (Parts 1–3) read well. The friction is in the mechanism vocabulary (module, backlash, fits) and in how the work is split between the Model and Assembly tabs. Gears, the belt and the motors are each touched in both tabs, and a member has to know which tab does what.

Two cross-cutting fixes would help most:

- One mechanism, one place. Creating a gear pair or belt drive in Model should also create its joint and link in Assembly, already set up. Today a member makes the gears in step 13 and links them again in step 17.
- A visible tool-set switcher. With Motion and Electronics turned on, the toolbar changes between model, electronics and print tools without a visible control. Tool-set tabs at the left of the toolbar would show what is available and where.

All of these fixes were adopted. Status gives each one's requirement ID in the design doc and whether this tutorial already shows the fixed behaviour.

| Step | Problem a new member may hit | Severity | Fix | Status |
|---|---|---|---|---|
| 13, 17 | Gears are made in Model and linked again in Assembly; two tools both called "gear" | High | Gear pair creates its revolute joints and 3 : 1 link automatically | UF-10 · step updated |
| 18–20 | Toolbar swaps to Electronics tools with no visible switch | High | A tool-set switcher on the Model toolbar: Model · Motion · Electronics (Print stays a workspace tab) | UF-11 · step updated |
| 13 | Module, pressure angle and backlash are unfamiliar | High | Choose tooth size as fine, medium or coarse with a printable minimum; show the ratio first; explain terms on hover | UF-12 · step updated |
| 8 | Mirror that swaps holes for a slot is an unusual idea | High | Mirror plainly, then a separate "Make this an idler end" step; or an idler-end library variant | UF-13 · step updated |
| 4 | Typing X −32, Y 64 before the plate exists; members won't know these numbers | Medium | Snap the motor to the rail's end with a "belt side" choice; show the offset as a draggable dimension | UF-14 · step updated |
| 15 | The pan motor is placed by hand under the pinion | Medium | "Drive this gear" on the pinion adds the motor, shaft bore and slots in one step | UF-15 · step updated |
| 6, 14 | Slip and press fits are new; the gap is too small to see | Medium | Magnified section preview of the fit; Test fit result saved back to the printer profile | UF-16 · in the app; step unchanged |
| 11–12 | Joints live in Assembly; members look for them in Model | Medium | A "Make it move" button on the part opens the joint tools | UF-17 · in the app; step unchanged |
| 19 | Wiring assumes members know which driver pins to use | Medium | A pin map preset for "2-axis stepper controller" on the ESP32 | UF-18 · step updated |
| 21 | Keyframes are unfamiliar to most members | Medium | "Test full travel" one-click study: each joint to both limits, then both together | UF-19 · step updated |
| 23 | Export config doesn't say which firmware it writes for | Medium | Choose the firmware (FluidNC, Marlin, a custom script) when exporting | UF-20 · step updated |
| 10 | Eccentric spacers aren't explained | Low | Animated hint showing the spacer turned to close the gap | UF-21 · built (#140); step unchanged |
| 12 | Belt tension isn't modelled; how tight is "tight"? | Low | Tension note on the idler slot with a twang-test link | UF-22 · built (#140); step unchanged |

## Screens that worked well

- Parameters (step 2) carry through to the cut list and config (step 23): one number sets the slider's length.
- Sketching on a library part's face (step 7) gives holes that line up without measuring.
- Belt drive (step 12) gives the belt length, the clamp and the steps per mm in one dialog.
- Fit and Test fit (step 14) make a press-fit bearing approachable for a first-timer.
- The motion study with a camera envelope (step 21) catches the end-of-travel clearance before anything is printed.
- A finished Camera slider in the sample project gallery would let members skip to changing travel and the camera envelope; this tutorial is for learning how it's built.
