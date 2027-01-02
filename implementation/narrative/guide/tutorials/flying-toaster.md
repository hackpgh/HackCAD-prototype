---
title: "Flying Toaster Desk Toy"
---
# Tutorial: Flying Toaster Desk Toy

*Dec 9, 2026 · Brian Bogovich*

!!! info "Written during UX design"
    This tutorial was written during UX design, before the app existed. It describes the intended behaviour of HackCAD, and screens may differ from the finished app.

[Original tutorial (PDF)](https://github.com/hackpgh/HackCAD-prototype/blob/main/designdocs/HackCAD%20Tutorial%20Flying%20Toaster%20Desk%20Toy.pdf){ target=_blank }

## What you'll build

A desk toy: a printed toaster with wings that flap when a small motor turns, and glowing slots lit by LEDs. It is the most mechanical of the 3D-print tutorials and brings motion, electronics and multicolour printing into one project.

You start from a blank project. Along the way you'll learn:

- A rounded, two-layer body: a footprint with rounded corners, top edges rounded with smoothly blended corners, and a shell with an outer skin and an inner liner.
- Shapes on curved faces: an ellipse window, a trim bead swept round a corner, and a spring-loaded lever that prints in place.
- Four-bar linkage: a crank turning in a circle makes a wing rock up and down. You sketch the linkage, check it, and see the flap angle before you print.
- Joints and a motion study: revolute joints, a motor joint, and a plot of wing angle over one turn, with a collision check against the body.
- Split for printing: the body splits into two halves with alignment pins.
- Translucent diffusers: thin windows in a light-coloured material that spread the LED light.
- Electronics in the model: an ESP32 board, an LED strip and a motor driver placed as library parts, with a wiring list and a pin map exported for the code.
- Multicolour plates: colours set per body and per face, printed on a Bambu P1S with an AMS.

| Item | Detail |
|---|---|
| Project type | 3D print, with the Motion and Electronics tool sets |
| Time | About 3½ hours in HackCAD |
| You'll print | Two body halves (each two layers), a spring lever, two wings, the linkage parts, two windows |
| You'll buy | N20 geared motor (60 rpm, 6 V, dual shaft), ESP32-C3 SuperMini, 8 WS2812B LEDs, DRV8833 driver, M2 screws |
| Before this | The camera slider tutorial covers joints and gears; the Gridfinity tutorial covers sweeps and variants |

## How to read each step

Each step has a screenshot of the whole HackCAD window. Orange numbered callouts are what you do, in order. Blue is HackCAD showing you a selection, a preview or a value. Below each picture, the numbered list repeats the actions, Why says what the step is for, and What happens says what changes in your model. Dimensions are shown in the Guided style described in the Reference Guide.

## Part 1 · Project and parameters

### Step 1 · Create a 3D print project with motion and electronics

![Step 1: Create a 3D print project with motion and electronics](img/flying-toaster/step-01.jpg)

1. On the start screen, click 3D print.
2. Under Add tool sets, click + Motion and + Electronics.
3. Type the name flying-toaster, leave Millimetres, and click Create.

**Why:** the project type sets the printer, units and export format. Tool sets add tools without changing the type: Motion adds linkages, motor joints and motion studies; Electronics adds modules, wiring and pin maps.

**What happens:** an empty 3D print project. The library shows Motion and Electronics shelves, and the sketch toolbar has Linkage.

### Step 2 · Add the parameters

![Step 2: Add the parameters](img/flying-toaster/step-02.jpg)

1. Click Parameters.
2. Add the body sizes: body_w = 90, body_d = 60, body_h = 70, r_side = 8, r_top = 12.
3. Add the shell: wall = 2, gap = 1.5, liner = 1.2.
4. Add the linkage: crank_r = 6, coupler_l = 30, rocker_l = 18, ground_l = 28.
5. Add lever_travel = 30, wing_t = 2 and window_t = 1.2.

**Why:** the linkage lengths decide how far the wings flap. As parameters you can tune them later and watch the motion change.

**What happens:** fifteen parameters in four groups: Body, Shell, Linkage, Print.

## Part 2 · The toaster body

### Step 3 · Sketch the footprint with rounded corners

![Step 3: Sketch the footprint with rounded corners](img/flying-toaster/step-03.jpg)

1. Click the Top plane ▸ Sketch ▸ Rectangle, and draw a centred rectangle body_w × body_d (90 × 60).
2. In Corners, choose All the same and type =r_side with 8.
3. Click Finish sketch at the right end of the toolbar.

**Why:** rounding the footprint now gives the body its four rounded vertical edges as soon as you extrude it. One radius group keeps all four corners equal.

**What happens:** a fully defined rounded rectangle. One corner shows r_side = R8; the other three show = A. Hover any = A tag and the R8 dimension it copies lights up.

### Step 4 · Extrude the body

![Step 4: Extrude the body](img/flying-toaster/step-04.jpg)

1. Click Extrude and pick the footprint.
2. Set Distance to body_h (70) and name the body Body.

**Why:** the extrude turns the footprint into a solid. Its vertical edges are already round; its top edges are still sharp.

**What happens:** a 90 × 60 × 70 block with rounded vertical edges, shown in blue.

### Step 5 · Round the top edges with smooth corners

![Step 5: Round the top edges with smooth corners](img/flying-toaster/step-05.jpg)

1. Click Fillet, then click one top edge. Tangent chain selects the whole top loop, round the corners too.
2. Set Radius to r_top (12).
3. Set Corners to Smooth blend.

**Why:** at each top corner three rounds meet: two 12 mm top rounds and the 8 mm vertical round. A plain fillet would pinch there. Smooth blend fills each corner with one curved patch that is tangent to all three, so the corner is rounded on both axes and the print has no seams.

**What happens:** the top is rounded all round, and the four top corners become smooth domes (shown in blue).

### Step 6 · Shell the body into two layers

![Step 6: Shell the body into two layers](img/flying-toaster/step-06.jpg)

1. Click Shell and click the bottom face to leave it open.
2. Set Wall to wall (2) and Layers to 2: outer + liner.
3. Set Gap to gap (1.5) and Liner to liner (1.2), with 4 joining ribs.

**Why:** the outer layer is the part people see, so it carries the finish and the trim. The liner inside carries the working parts: the motor clip, the lever and the LEDs. The gap keeps clips and screws from showing through the outer skin, and the ribs tie the two layers together.

**What happens:** a section view opens and shows the two layers: a 2 mm outer skin, a 1.5 mm gap and a 1.2 mm liner, joined by ribs under the top.

### Step 7 · Cut the bread slots and the lever slot

![Step 7: Cut the bread slots and the lever slot](img/flying-toaster/step-07.jpg)

1. Sketch two Slot shapes on the top, 30 × 6 and 16 apart.
2. Sketch a Slot on the front face near the left end, 4 wide and 38 tall.
3. Click Extrude ▸ Cut ▸ Through all layers.

**Why:** Through all layers cuts the outer skin and the liner in one step, so each opening lines up through both.

**What happens:** two bread slots in the top and a lever slot in the front.

### Step 8 · Add the spring-loaded lever

![Step 8: Add the spring-loaded lever](img/flying-toaster/step-08.jpg)

1. Sketch the lever's stem in the lever slot and extrude it; then sketch an Ellipse on its end for the knob, extrude it 8 and fillet it 1.
2. Click Spring and pick the lever and the liner.
3. Set Type to Zigzag flexure, 4 turns and Travel to lever_travel (30).
4. Keep Clearance at 0.4 · print-in-place; click Test fit if you haven't printed one for this printer yet.

**Why:** the lever and its spring print in one piece with the liner. The spring is a thin zigzag that bends, so there's no metal spring to buy, and the 0.4 mm clearance keeps the lever free in its slot. Press the lever and it springs back up.

**What happens:** a Lever + spring body appears in the tree, with the knob outside the front and the spring (dashed) behind the front wall.

### Step 9 · Sweep the decorative trim

![Step 9: Sweep the decorative trim](img/flying-toaster/step-09.jpg)

1. Sketch a Spline on the front face: a swoosh that starts low beside the lever and rises to the right-hand corner.
2. Click Sweep: profile Circle Ø2, path the swoosh, Follow face on, Join to the outer layer.
3. Sweep two small grooves round the base the same way, as a Cut, for the base band.

**Why:** trim is what makes it look like a toaster. Follow face keeps the bead on the surface as the path runs round the rounded corner onto the side, which a flat sketch can't do on its own.

**What happens:** a raised bead sweeps along the front and wraps round the corner; two grooves ring the base.

### Step 10 · Draw the oval window with Ellipse

![Step 10: Draw the oval window with Ellipse](img/flying-toaster/step-10.jpg)

1. Click the front face ▸ Sketch ▸ Ellipse.
2. Click the centre on the vertical centre line, 40 up from the base.
3. Drag out the long axis and type =window_w with 50, then the short axis and type =window_h with 30.
4. Click Finish sketch, then Extrude ▸ Cut ▸ Through all layers, and Mirror the cut to the back face.

**Why:** an ellipse is set by its centre and its two axes. With the centre on the construction line the window stays centred if body_w changes, and named axes let you resize it from Parameters.

**What happens:** an oval opening through both layers on the front and the back. Step 18 fills them with translucent windows.

### Step 11 · Split both layers into halves

![Step 11: Split both layers into halves](img/flying-toaster/step-11.jpg)

1. Click Split and pick the Right plane, through the middle.
2. Keep 3 alignment pins and M2 screw bosses in the liner.
3. Check Bodies: Outer + liner, both, so both layers split together.

**Why:** each half prints flat on its cut face, and the outer skin needs no supports. Splitting both layers at once keeps the gap and the ribs matched in each half.

**What happens:** Body left and Body right, each with its outer skin and liner, three pins and two screw bosses. The lever stays one part, in the left half.

## Part 3 · The flapping wings

### Step 12 · Place the motor

![Step 12: Place the motor](img/flying-toaster/step-12.jpg)

1. Open the Library ▸ Motion shelf and drag N20 geared motor 60 rpm, dual shaft into the body, shafts pointing out of both sides.
2. In the panel, set Insert as Part + mount: HackCAD cuts the shaft hole and adds a clip that holds the motor in Body right.
3. Type body_h - 36 for the shaft height.

**Why:** the motor is a bought part with a known size. Inserting it with its mount gives you the hole and a holder that fit it, and the shaft becomes the crank's pivot.

**What happens:** the motor appears inside with the bought chip. A shaft hole and a clip appear in Body right, listed in History as their own Motor mount feature that you can edit or suppress.

### Step 13 · Sketch the four-bar linkage

![Step 13: Sketch the four-bar linkage](img/flying-toaster/step-13.jpg)

1. Sketch on the right face of the body. Click Linkage in the Motion group.
2. Click the motor shaft for the crank pivot, then click up and towards the back, 28 mm away, for the rocker pivot.
3. Type the lengths in the panel: crank crank_r, coupler coupler_l, rocker rocker_l. Ground fills in as ground_l.
4. Read the Check row: it names the linkage type as you type. (Suggest proposes lengths for a target swing angle.)

**Why:** a four-bar linkage turns rotation into rocking. The crank goes all the way round; the rocker, which holds the wing, swings back and forth. The check tells you whether your lengths do that.

**What happens:** four lines with pivot dots, each length dimensioned with its name. The check says Crank–rocker · crank turns fully · rocker swings 43°.

### Step 14 · Turn the linkage into parts

![Step 14: Turn the linkage into parts](img/flying-toaster/step-14.jpg)

1. Select the linkage sketch ▸ Make links.
2. Set Thickness 3, Width 6, Pin Ø 2 with Running fit.
3. Tick Stack in layers so the links don't hit each other.

**Why:** Make links draws each bar as a printable part with holes at the pivots. Stacking puts the crank, coupler and rocker on separate layers so they pass over each other.

**What happens:** three link bodies (Crank, Coupler, Rocker), each with the print chip, and three pin holes.

### Step 15 · Add the joints and the motor drive

![Step 15: Add the joints and the motor drive](img/flying-toaster/step-15.jpg)

1. Click the Assembly tab ▸ Joint and choose Revolute. Click each pin hole and its matching hole: crank on the shaft, crank to coupler, coupler to rocker, rocker to the body.
2. Right-click the motor ▸ Drive ▸ Motor joint: speed from the part, 60 rpm.

**Why:** joints say how parts may move. The motor joint makes the crank the input, so you can run the mechanism instead of dragging it.

**What happens:** the Joints list shows four revolute joints and one motor. Dragging the crank moves the whole linkage.

### Step 16 · Draw a wing and mirror the mechanism

![Step 16: Draw a wing and mirror the mechanism](img/flying-toaster/step-16.jpg)

1. Sketch on the rocker's face: a wing outline with three feather tips using Arc and Spline. Extrude wing_t and Join to the rocker.
2. Select the wing mechanism ▸ Mirror mechanism about the Right plane. It copies the bodies, joints and drive together; Shared input is on, so the mirrored crank sits on the motor's second shaft.

**Why:** both wings need to flap together. Mirroring with a shared shaft gives two matching linkages on one motor, and both wings follow any change to the first.

**What happens:** two wings, one on each side. The tree shows Wing mechanism and Wing mechanism (mirror).

### Step 17 · Run a motion study and tune the flap

![Step 17: Run a motion study and tune the flap](img/flying-toaster/step-17.jpg)

1. Click Motion ▸ One turn of motor.
2. Click Plot ▸ Rocker angle. The flap is 43°. Drag the scrubber under the plot to move the model to any moment.
3. In Parameters, change rocker_l to 15. Click Run again.
4. Read Results: Collision check is on by default.

**Why:** a shorter rocker swings further for the same crank. The plot shows the result before you print, and the collision check shows whether the wing hits the body. Links that a joint connects are not compared with each other.

**What happens:** the plot now shows a 51° flap beside the earlier curve, which is dashed. Results: No collisions.

## Part 4 · Lights

### Step 18 · Make translucent windows

![Step 18: Make translucent windows](img/flying-toaster/step-18.jpg)

1. Click the edge of the oval opening from step 10 ▸ Extrude ▸ New body, window_t thick.
2. Set Inset to 0.2 all round, so the window presses into the opening.
3. Name it Window, set Material to PETG translucent, and Mirror it to the back.

**Why:** a thin layer of light-coloured plastic spreads LED light into a soft glow. A separate body can have its own material and colour, and the inset leaves a press-fit gap.

**What happens:** two Window bodies, shown see-through in the view, each with the print chip and a translucent swatch. View ▸ Show print colours shows them in their filament colour instead.

### Step 19 · Place the ESP32, LEDs and driver

![Step 19: Place the ESP32, LEDs and driver](img/flying-toaster/step-19.jpg)

1. Open the Library ▸ Electronics shelf.
2. Drag ESP32-C3 SuperMini onto the floor of Body left, Insert as Part + standoffs.
3. Drag WS2812B strip, 8 LEDs under the slots and the windows. Drag DRV8833 motor driver next to the ESP32.
4. Click Design check.

**Why:** boards and LEDs are bought parts with real sizes. Placing them in the model shows whether everything fits, and the standoffs hold the board for screws.

**What happens:** three bought parts inside the body. The check reports 3 mm clear around every part and the USB port lined up with a side hole.

### Step 20 · Wire it and export the pin file

![Step 20: Wire it and export the pin file](img/flying-toaster/step-20.jpg)

1. Click Wiring in the Electronics tools.
2. Click each pin, then where it goes: LED DIN to GPIO 8; driver IN1 and IN2 to GPIO 4 and GPIO 5; driver OUT1 and OUT2 to the motor; 5V and GND to all.
3. Click Pin map ▸ Export as Arduino header.

**Why:** the wiring list is the single record of what connects to what. The exported header means your code uses the same pin numbers as the model, so they can't drift apart.

**What happens:** a wiring list with seven connections, a wire-length estimate for each, and toaster_pins.h with #define LED_PIN 8, MOTOR_IN1 4, MOTOR_IN2 5. Wires show in the model as thin lines; on a bigger board you can paste a pin list instead of clicking.

## Part 5 · Multicolour printing

### Step 21 · Assign colours and emboss a label

![Step 21: Assign colours and emboss a label](img/flying-toaster/step-21.jpg)

1. Click the Print tab ▸ Printer ▸ Bambu P1S + AMS. The Filaments list shows four slots.
2. Set slot 1 Silver PLA, slot 2 White PLA, slot 3 Black PLA, slot 4 Natural PETG.
3. Drag a colour onto each body, or right-click it and pick a swatch: body halves silver, wings (with their rockers) white, crank and coupler black, windows natural.
4. Click Text, then the front face below the window. Type TOAST, keep Emboss (raise) with 0.6 mm, and click OK. Then give the raised letters the colour Black.

**Why:** with an AMS, one print can use up to four filaments. Colour belongs to bodies and faces, so the embossed text prints black on a silver body without a separate part.

**What happens:** the model shows print colours. The filament list shows how many grams of each colour the project uses.

### Step 22 · Lay out the plates and check supports

![Step 22: Lay out the plates and check supports](img/flying-toaster/step-22.jpg)

1. Click Pack ▸ Auto. HackCAD orients each body flat side down.
2. Click Supports to check overhangs.

**Why:** each body has a flat face from the split or the extrude. Laying parts on those faces means no supports. The check shows any overhang over 45° in red.

**What happens:** two plates: the body halves on plate 1, the wings, links and windows on plate 2. Supports: none needed.

### Step 23 · Export to the slicer and the parts list

![Step 23: Export to the slicer and the parts list](img/flying-toaster/step-23.jpg)

1. Click Export 3MF ▸ Bambu Studio: plates, colours and filament slots go with it.
2. Click Export ▸ Bill of materials.

**Why:** Bambu Studio reads the plates and colours from a 3MF, so you don't set them again. The bill of materials is your shopping list for the bought parts.

**What happens:** flying-toaster.3mf opens in Bambu Studio with both plates. The BOM lists the motor, ESP32, LED strip, driver and 8 M2 × 6 screws, with library links.

### Step 24 · Publish to the space gallery

![Step 24: Publish to the space gallery](img/flying-toaster/step-24.jpg)

1. Click Project ▸ Publish as sample project.
2. Choose the HackPGH gallery and tick Include pin map. The motion study goes along by itself.

**Why:** a sample project is a whole project that others can start from, unlike a template part. Including the study and the pin map lets the next maker change the linkage and keep the code in step.

**What happens:** Flying toaster appears in the gallery on the start screen with a flapping preview.

## Usability review

This tutorial joins three tool sets in one project, so the main risk is a member losing track of which tab or shelf a tool lives in. The linkage and motion steps are the new ideas; the rest reuses what earlier tutorials teach.

All of these fixes were adopted. Status gives each one's requirement ID in the design doc and whether this tutorial already shows the fixed behaviour.

| Step | Problem a new member may hit | Severity | Fix | Status |
|---|---|---|---|---|
| 13 | Members don't know what lengths make a working linkage | High | The Check row names the linkage type live as you type, and a Suggest button proposes lengths for a target flap angle | UF-73 · step updated |
| 16 | Mirroring parts and joints together, with a shared input, is easy to get half right | High | Mirror mechanism: one command that copies bodies, joints and drive, with the shared input on by default | UF-74 · step updated |
| 17 | The plot and the 3D view are separate; members miss which wing position a point on the plot means | Medium | A scrubber under the plot that moves the model to that moment | UF-75 · step updated |
| 20 | Clicking pin to pin is slow when a board has many connections | Medium | Paste a pin list into the wiring list, and show wires in the model as thin lines | UF-76 · step updated |
| 12 | Part + mount hides what was cut into the body | Medium | The mount appears in History as its own feature that can be edited or suppressed | UF-77 · step updated |
| 21 | Colour by drag is not discoverable | Low | Colour swatches in the body's right-click menu as well | UF-78 · step updated |
| 18 | Translucent material is shown see-through, which can hide the parts behind it | Low | A view toggle: Show print colours / Show materials | UF-79 · step updated |

## Screens that worked well

- The linkage check (step 13) turns a mechanical rule into one plain sentence with the flap angle.
- Changing rocker_l and rerunning the study (step 17) shows parameters driving motion, not only shape.
- The exported pin map (step 20) ties the model to the code, which no other tool at the space does.
- Publishing a whole sample project (step 24) gives members a working starting point, as the handheld tutorial suggested.
