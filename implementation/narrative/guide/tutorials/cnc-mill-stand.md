---
title: "CNC Mill Stand and Control Panel"
---
# Tutorial: CNC Mill Stand and Control Panel

*Dec 9, 2026 · Brian Bogovich*

!!! info "Written during UX design"
    This tutorial was written during UX design, before the app existed. It describes the intended behaviour of HackCAD, and screens may differ from the finished app.

[Original tutorial (PDF)](https://github.com/hackpgh/HackCAD-prototype/blob/main/designdocs/HackCAD%20Tutorial%20CNC%20Mill%20Stand%20and%20Control%20Panel.pdf){ target=_blank }

## What you'll build

A rolling stand for a desktop CNC mill. A plywood cabinet carries the mill on top and three drawers for bits and clamps. An angled control pod on the front holds an emergency stop, buttons, a rotary encoder and a small display, wired to an ESP32. Printed parts finish it: an enclosure for the mill's controller board and a tool rack for collets and end mills.

You start from a blank project. The tutorial shows how one HackCAD project mixes four ways of making things, and keeps their outputs apart:

- Reference bodies: the mill itself is a measured box that the stand fits around but never makes.
- Woodworking tools: a cabinet and drawers built from real plywood stock, with joinery and a sheet layout.
- A set angle: the control pod's face slopes at 30°, dimensioned the same way as the bracket in the Reference Guide.
- Footprint parts: placing a library button cuts its own mounting hole.
- One project, four outputs: a cut list for the shop, a DXF for the laser, a 3MF for the printer, and a wiring list.

| Item | Detail |
|---|---|
| Project type | Woodworking, with the Electronics and 3D print tool sets |
| Time | About 2½ hours in HackCAD; a weekend to build |
| You'll cut | 3/4 in plywood: 1 sheet, plus 1/2 in plywood for drawer boxes |
| You'll laser | One 1/8 in acrylic panel with engraved labels |
| You'll print | Controller enclosure and lid, tool rack |
| You'll buy | E-stop, 3 buttons, rotary encoder, 2.4 in display, ESP32, relay module, 3 pairs of drawer slides, 4 locking casters |
| Before this | Step 1 of any tutorial: know the Model tree, toolbar and right panel |

## How to read each step

Each step has a screenshot of the whole HackCAD window. Orange numbered callouts are what you do, in order. Blue is HackCAD showing you a selection, a preview or a value. Below each picture, the numbered list repeats the actions, Why says what the step is for, and What happens says what changes in your model. Dimensions are shown in the Guided style described in the Reference Guide.

## Part 1 · Project, parameters and the mill

### Step 1 · Create a Woodworking project with two tool sets

![Step 1: Create a Woodworking project with two tool sets](img/cnc-mill-stand/step-01.jpg)

1. Click Woodworking.
2. Under Add tool sets, turn on Electronics and 3D print.
3. Type the project name mill-stand and keep Inches.
4. Click Create.

**Why:** most of the stand is plywood, so Woodworking is the base type: inches and fractions, stock materials and cut lists. The tool sets add what the rest needs: modules and wiring for the control panel, printers and fits for the printed parts.

**What happens:** the Model workspace opens empty, with the Lumber, Sheet goods and Hardware shelves in the library.

### Step 2 · Measure the mill and record it as parameters

![Step 2: Measure the mill and record it as parameters](img/cnc-mill-stand/step-02.jpg)

1. Click Parameters.
2. Add mill_w = 17, mill_d = 16 and mill_h = 15: your mill's width, depth and height in inches, measured at the widest points.
3. Add clear = 2 (space around the mill) and top_h = 30 (working height).
4. Click Done.

**Why:** the stand is sized from the mill, not the other way round. Measure once, type the numbers in, and every panel follows. If you replace the mill later, change three numbers.

**What happens:** five project parameters appear in the Parameters panel. Nothing is drawn yet.

### Step 3 · Add the mill as a reference body

![Step 3: Add the mill as a reference body](img/cnc-mill-stand/step-03.jpg)

1. From the Machines shelf, drag Shapeoko 3 XL into the viewport. For a machine that isn't listed, click Insert part ▸ Reference box instead.
2. For a box, set the size to mill_w × mill_d × mill_h.
3. Name it Mill and leave Reference ticked.

**Why:** a reference body is something you design around but don't make. It's checked for clearance like any other part, but it never appears on the cut list, print plates or BOM. If your mill's maker offers a STEP file, Import STEP works the same way and gives a truer shape.

**What happens:** a grey, see-through box appears on the origin with a ref chip in the tree. Its dimensions show the parameter names and values. A library machine also carries its travel envelope, which you'll use in step 15.

## Part 2 · Plywood cabinet and drawers

### Step 4 · Choose the plywood

![Step 4: Choose the plywood](img/cnc-mill-stand/step-04.jpg)

1. In the Library, click the Sheet goods shelf.
2. Click Plywood, 3/4 in (birch) and choose Set as project stock.
3. Check the actual thickness: 0.71 in.

**Why:** plywood sold as 3/4 in is really about 23/32 in. HackCAD uses the actual thickness, so dadoes and drawer openings come out right the first time. The value is available everywhere as stock.thickness.

**What happens:** new wood bodies default to this stock, and the cut list will nest parts on 48 × 96 in sheets.

### Step 5 · Build the cabinet from its outside size

![Step 5: Build the cabinet from its outside size](img/cnc-mill-stand/step-05.jpg)

1. Click Cabinet.
2. Set Width mill_w + 2*clear (21), Depth mill_d + 2*clear + 6 (26) and Height top_h - 3 (27, leaving 3 in for casters).
3. Leave Joinery on Dado and rabbet and Back on 1/4 in, in a groove.
4. Click OK.

**Why:** a cabinet is five panels and their joints. The Cabinet tool makes them from the outside size and the stock, so you set three numbers instead of drawing ten sketches. The extra 6 in of depth leaves room in front of the mill for the control pod.

**What happens:** top, bottom, two sides and a back appear as separate bodies with cut chips, joined by dadoes sized to stock.thickness. Every size shows its formula and value. The panel then lists the five panels, each with Edit joint and Edit panel; hovering a row highlights that panel in the view.

### Step 6 · Add three drawers

![Step 6: Add three drawers](img/cnc-mill-stand/step-06.jpg)

1. Click the cabinet's front opening, then Drawers.
2. Set Count to 3 and Heights to Graduated (smallest on top).
3. Choose Slides: side mount, 22 in, 1/2 in gap from the Hardware shelf.
4. Leave Boxes on 1/2 in plywood, rabbet joints and Fronts on Overlay 3/8 in.

**Why:** drawer boxes have to be exactly the opening width minus the slide gaps, which is where hand-drawn drawers usually go wrong. The tool reads the gap from the slide part and sizes each box to suit.

**What happens:** three drawers fill the opening, each with a box, a front and a pair of slides. The slides are bought parts; the boxes and fronts go on the cut list.

## Part 3 · The angled control pod

### Step 7 · Sketch the pod's side with a 30° face

![Step 7: Sketch the pod's side with a 30° face](img/cnc-mill-stand/step-07.jpg)

1. Click the cabinet top's front strip, in front of the mill. It's too narrow to sketch on, so HackCAD offers Sketch on a plane through this: choose the Right plane.
2. Draw the pod's side: 6 in deep, 1 1/2 in tall at the front, with a sloping top line back to the rear.
3. Press D, click the base line and the sloping line, move the mouse into the angle between them, and type =face_angle with 30.
4. Dimension the front height 1 1/2 and the depth 6. HackCAD shows the rear height it works out: (4.96).

**Why:** the sloped face is what makes the panel comfortable to reach over the mill. Setting the angle, not the rear height, keeps the slope you chose when you change the depth. The rear height is a reference value: shown, not set.

**What happens:** the side profile is black (fully defined), with face_angle = 30° on an arc between the two lines.

### Step 8 · Make the pod: plywood sides, acrylic face

![Step 8: Make the pod: plywood sides, acrylic face](img/cnc-mill-stand/step-08.jpg)

1. Click Extrude, pick the profile and type 9 for the pod's width. Set Operation to New body and name it Pod.
2. Click Shell: wall stock.thickness, and open the sloping face and the bottom.
3. Click the opening in the sloping face ▸ Panel: Acrylic 1/8 in, Process: laser, inset into a 1/8 in rabbet.

**Why:** the wood box and the acrylic face are made in different shops. Giving the face its own body and the laser process sends it to the laser cutter's export, not the cut list.

**What happens:** the pod sits on the cabinet's front edge with a clear face panel tagged laser.

### Step 9 · Place the controls as footprints

![Step 9: Place the controls as footprints](img/cnc-mill-stand/step-09.jpg)

1. From the Electronics shelf, drag E-stop, 22 mm, three Momentary button, 16 mm, a Rotary encoder and a Display, 2.4 in SPI onto the acrylic face.
2. Check the insert mode in the right panel: Footprint.

**Why:** in Footprint mode a library part cuts the hole it needs into the face it lands on: a round hole with an anti-rotation flat for the buttons, a window and screw holes for the display. The holes move with the part.

**What happens:** six parts sit on the face, each with its mounting hole cut in the acrylic.

### Step 10 · Lay the controls out with constraints

![Step 10: Lay the controls out with constraints](img/cnc-mill-stand/step-10.jpg)

1. Select the three buttons ▸ Distribute evenly, spacing =btn_gap = 1 1/4.
2. Select the buttons and the encoder ▸ Align centres.
3. Dimension the E-stop from the face's left edge 1 1/4 and the display from the top edge 3/4.

**Why:** a panel looks right when its parts line up. Equal spacing and alignment are constraints, so the layout stays tidy when you change a part or the pod's width.

**What happens:** the controls line up in a row under the display, with equal gaps shown as = btn_gap tags and the position dimensions outside the face.

### Step 11 · Engrave labels and wire the panel

![Step 11: Engrave labels and wire the panel](img/cnc-mill-stand/step-11.jpg)

1. Click Text, then the face under a control, type STOP and choose Engrave (sink) with Depth 0.01 in. Click OK, and do the same for START, HOLD and HOME: a text is one line.
2. Drag an ESP32 DevKit and a Relay module, 1 channel inside the pod.
3. Click Wiring, then click each control and the ESP32 pin it uses; wire the E-stop through the relay to the mill's power.

**Why:** engraved labels are cut by the laser in the same job as the holes. The wiring list records which control goes to which pin, so the firmware and the hardware match. The E-stop goes through the relay because it must cut power even if the ESP32 crashes.

**What happens:** the labels appear as engraved text on the face, and the right panel lists six connections with cable lengths. Design check says "The E-stop breaks the mill's power through the relay." An E-stop wired only to a GPIO pin is an error. The check helps you to find mistakes; it does not certify the machine.

## Part 4 · Printed parts

### Step 12 · Enclose the mill's controller board

![Step 12: Enclose the mill's controller board](img/cnc-mill-stand/step-12.jpg)

1. Click Insert part ▸ Reference board and type the board's size as measured: 100 mm × 70 mm, with four mounting holes 92 × 62 mm apart.
2. Add Ports on its edges where the USB and power sockets are, by clicking the edge and typing each port's width and height.
3. Click Enclosure, pick the board, and set Wall 2 mm, Fan 40 mm on the lid, Lid Snap fit.
4. Set the body's Process to print.

**Why:** the mill's own controller isn't in the library, so you describe it as a reference board: an outline, holes and ports. That's enough for the Enclosure tool to place standoffs and openings. Millimetres are fine in an inch project; HackCAD converts and keeps what you typed. If you'd rather not measure, **Board from a photo…** in the Reference board panel lets you trace a phone photo of the board with a ruler beside it.

**What happens:** a printed box with standoffs, port openings, a fan grille and a snap-fit lid appears. It's mounted on the cabinet's right side with four screws from the Hardware shelf.

### Step 13 · Print a rack for collets and end mills

![Step 13: Print a rack for collets and end mills](img/cnc-mill-stand/step-13.jpg)

1. Sketch a rectangle 5 in × 1 1/2 in on the cabinet's right side, below the enclosure, and Extrude it 1 in out as a new body, Rack, process print.
2. Drop an ER11 collet from the Hardware shelf onto the top face in Footprint mode; it cuts a tapered pocket with a clearance fit.
3. Click Pattern ▸ Linear, =collets = 6 along the length, and 2 rows. Make the back row 1/8 in end mill holes instead.
4. Fillet the top edges 1/16 in.

**Why:** a rack sized from the real collet holds each one snugly and upright. The pattern count is a parameter, so a longer rack for more collets is one number.

**What happens:** a printed rack with six collet pockets and six end-mill holes sits on the side of the cabinet.

## Part 5 · Assemble, check and output

### Step 14 · Make the drawers slide

![Step 14: Make the drawers slide](img/cnc-mill-stand/step-14.jpg)

1. Click the Assembly tab.
2. Click Joint, choose Slider, then click the top drawer and its slide. Set Limits 0 to slide.travel (22).
3. Repeat for the other two drawers, or select all three and click Same as first.
4. Drag a drawer open to test it.

**Why:** a drawer that opens into a caster, a leg or the person standing there is a design mistake you only find in the shop. The slide part carries its own travel, so the limit is right without measuring.

**What happens:** each drawer slides out to full extension and stops. The mill, pod and cabinet are Fixed joints, added automatically because they touch.

### Step 15 · Check clearances around the mill

![Step 15: Check clearances around the mill](img/cnc-mill-stand/step-15.jpg)

1. Select the Mill reference body ▸ Show travel envelope. The library machine already knows its travel, X 11.8 in and Y 7.1 in; for a box, type them. Add clear all round.
2. Click Interference.
3. Click Open all drawers in the panel and run it again.

**Why:** the mill's gantry sweeps further than its footprint. The travel envelope is a second reference body showing where the moving parts go, so you can see whether the pod sits in the way.

**What happens:** HackCAD reports no overlaps. The pod is 1.4 in clear of the envelope's front edge, shown as a reference dimension.

### Step 16 · Export by process

![Step 16: Export by process](img/cnc-mill-stand/step-16.jpg)

1. Click Export ▸ By process.
2. Check the four groups: Cut (plywood parts), Laser (acrylic face), Print (enclosure, lid, rack), Electronics (wiring list).
3. Check the laser file: the HackPGH laser profile already sets DXF, cut and engrave on separate layers, with the layer names and colours the laser software expects. Click Export all.

**Why:** each shop wants a different file. Grouping by process means the laser operator gets one DXF with cuts and engraving on separate layers, the printer gets one 3MF, and the wood shop gets a cut list, all from one model.

**What happens:** a folder named mill-stand appears with a subfolder per process.

### Step 17 · Lay out the plywood sheet

![Step 17: Lay out the plywood sheet](img/cnc-mill-stand/step-17.jpg)

1. Click Cut list, then the tab Sheet layout.
2. Check Keep grain direction: the drawer fronts run the same way.
3. Set Kerf 1/8 in and click Optimise.

**Why:** parts are nested on real 48 × 96 in sheets with the saw's kerf between them, so you know before you shop how many sheets to buy and where to make the first cuts.

**What happens:** all 3/4 in parts fit on one sheet at 81% use; the 1/2 in drawer boxes take a second, part sheet. The layout prints as a PDF with each part labelled.

### Step 18 · Finish: BOM and plans

![Step 18: Finish: BOM and plans](img/cnc-mill-stand/step-18.jpg)

1. Look over the finished stand in the Assembly tab.
2. Click Print BOM.
3. Click Plans to make dimensioned drawings of the cabinet and pod.

**Why:** the BOM groups everything by how you get it, so one page tells you what to cut, what to laser, what to print and what to buy. The plans are drawn in the Standard dimension style, ready for the shop.

**What happens:** you get a BOM and a plan set. Change mill_w and print both again for a different mill.

## Usability review

This project is the best test of mixed processes, and the per-process export (step 16) is its strongest moment. The friction is in two places: woodworking tools that hide a lot behind one dialog (Cabinet, Drawers), and electronics steps that assume the member knows which pins and wiring are safe.

All of these fixes were adopted. Status gives each one's requirement ID in the design doc and whether this tutorial already shows the fixed behaviour.

| Step | Problem a new member may hit | Severity | Fix | Status |
|---|---|---|---|---|
| 11 | E-stop wiring is a safety matter; a member may wire it only to the ESP32 | High | E-stop library part carries a rule: it must break power directly or through a relay. Design check flags an E-stop wired only to a GPIO | UF-01 · step updated |
| 5 | Cabinet makes ten bodies at once; members can't see how to change one panel | High | After OK, show the panels as a list with Edit joint and Edit panel per row; highlight on hover | UF-02 · step updated |
| 6 | Graduated drawer heights and overlay fronts are woodworking terms | Medium | Thumbnails for each choice in the dialog; hover shows the opening and gaps in section | UF-03 · in the app; step unchanged |
| 3 | Members may not know a STEP file exists for their mill, or trust a box | Medium | Library entries for the common machines at HackPGH (Shapeoko 3 XL, the Genmitsu) as reference bodies | UF-04 · step updated |
| 7 | Sketching on a plane through a face (not on the face) is a new idea | Medium | When a face is too small or the wrong way round, offer Sketch on a plane through this automatically | UF-05 · step updated |
| 9 | Footprint vs Part vs Reference insert modes aren't obvious | Medium | Show the cut hole as a ghost while dragging; mode chip on the part's tree row | UF-06 · in the app; step unchanged |
| 12 | Measuring a board and its ports by hand is slow | Medium | Board from a photo: trace a phone photo taken with a ruler, then type the true length | UF-07 · step updated |
| 15 | The travel envelope must be typed from the mill's spec sheet | Low | Library machine entries include their envelope | UF-04 · step updated |
| 17 | Kerf and grain options are unfamiliar to non-woodworkers | Low | Defaults from the space's saw profile; a one-line explanation on hover | UF-08 · in the app; step unchanged |
| 16 | Members may not know what layer setup the laser software expects | Low | HackPGH laser profile with layer names and colours preset | UF-09 · step updated |

## Screens that worked well

- Parameters from measurement (step 2) make the whole stand follow the mill.
- The 30° face (step 7) reuses the angle dimension exactly as the Reference Guide teaches it.
- Footprint controls (step 9) and layout constraints (step 10) make a tidy panel without measuring holes.
- Export by process (step 16) turns one model into four shops' files in one click.
