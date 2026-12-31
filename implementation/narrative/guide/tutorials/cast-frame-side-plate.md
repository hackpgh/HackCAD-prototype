---
title: "Cast-Frame CNC Side Plate"
---
# Tutorial: Cast-Frame CNC Side Plate

*Dec 9, 2026 · Brian Bogovich*

!!! info "Written during UX design"
    This tutorial was written during UX design, before the app existed. It describes the intended behaviour of HackCAD, and screens may differ from the finished app.

[Original tutorial (PDF)](https://github.com/hackpgh/HackCAD-prototype/blob/main/designdocs/HackCAD%20Tutorial%20Cast-Frame%20CNC%20Side%20Plate.pdf){ target=_blank }

## What you'll build

The gantry side plate of a scratch-built CNC mill, loosely based on a Shapeoko 3, cast in aluminium from a 3D-printed pattern and then machined. Two identical plates carry the gantry: each rides a C-beam rail on four V-wheels, holds one end of the X beam, and carries the nut for the Y lead screw on its side.

You start from a blank project. The tutorial follows one part through three states that HackCAD keeps linked:

- Finished part: what the plate must be after machining, with its fits and tolerances.
- Pattern: the finished part plus draft, machining allowance and shrink, printed in PLA for the foundry or the space's sand-casting setup.
- As-cast part: what comes out of the sand, used as the stock for machining.

Change the finished part and the pattern and the machining both follow. Along the way it covers a larger assembly, a lead screw link and a drawing with fits.

| Item | Detail |
|---|---|
| Project type | Machining, with the Casting and Electronics tool sets |
| Time | About 3 hours in HackCAD; casting and machining are separate sessions |
| You'll print | One side-plate pattern in PLA (it casts both plates) |
| You'll cast | Two side plates, A356 aluminium, green sand |
| You'll machine | Mounting face, wheel and screw holes, bearing bore, on the industrial mill |
| You'll buy | C-beam rails, V-wheel kits, TR8 × 8 lead screws and nuts, NEMA 23 motors, controller and drivers |
| Before this | The camera slider tutorial (joints, belt and gear links) helps but isn't required |

## How to read each step

Each step has a screenshot of the whole HackCAD window. Orange numbered callouts are what you do, in order. Blue is HackCAD showing you a selection, a preview or a value. Below each picture, the numbered list repeats the actions, Why says what the step is for, and What happens says what changes in your model. Dimensions are shown in the Guided style described in the Reference Guide.

!!! warning "Safety"
    Pouring molten aluminium needs training, a dry mould and proper protective gear. HackCAD designs the pattern; follow the space's foundry procedure for the pour.

## Part 1 · Project, parameters and rails

### Step 1 · Create a Machining project with Casting and Electronics

![Step 1: Create a Machining project with Casting and Electronics](img/cast-frame-side-plate/step-01.jpg)

1. Click Machining.
2. Under Add tool sets, turn on Casting and Electronics.
3. Type the project name castframe and choose Millimetres.
4. Click Create.

**Why:** the side plate ends up as a machined metal part, so Machining is the base type: tolerances, fits, stock and toolpaths. The Casting tool set adds patterns, draft and shrink; Electronics adds the controller and wiring.

**What happens:** the Model workspace opens with the Profiles, Motion and Hardware shelves in the library.

### Step 2 · Set the machine's size

![Step 2: Set the machine's size](img/cast-frame-side-plate/step-02.jpg)

1. Click Parameters.
2. Add work_x = 400 and work_y = 400: the cutting area in millimetres.
3. Add rail_y = work_y + 220 and beam_x = work_x + 160: the rail and beam lengths, with room for the gantry.
4. Add wheel_sp = 100 (wheel spacing along the rail) and plate_t = 10 (plate thickness).

**Why:** the whole machine scales from its cutting area. Rails, beam, lead screws and the plate's wheel holes all read these values.

**What happens:** six parameters appear; nothing is drawn yet.

### Step 3 · Insert the rails, beam and lead screws

![Step 3: Insert the rails, beam and lead screws](img/cast-frame-side-plate/step-03.jpg)

1. From the Profiles shelf, drag C-beam 40 × 80 into the viewport twice for the Y rails. Set Length rail_y and place them work_x + 80 apart.
2. Drag a third C-beam across their ends for the X beam: Length beam_x, 60 mm above the rails.
3. From the Motion shelf, drag Lead screw TR8 × 8 along each rail: Length rail_y - 40, with an anti-backlash nut.

**Why:** these are the bought parts the side plate has to fit. Placing them first means the plate's holes can be projected from real parts instead of measured.

**What happens:** two rails, a beam and two lead screws sit on the origin, all tagged bought, with lengths shown as rail_y = 620 and beam_x = 560.

## Part 2 · The finished side plate

### Step 4 · Sketch the plate on the rail's side, projecting real parts

![Step 4: Sketch the plate on the rail's side, projecting real parts](img/cast-frame-side-plate/step-04.jpg)

1. Click the outer face of the left rail, then Sketch.
2. Click Project ▸ From part and pick from each part's named features: the rail's two outer V-slots, the X beam's end, and the lead screw nut's mounting holes.
3. Draw a Rectangle 200 × 190 around them. In Corners, choose Top / bottom: top pair =r_top = 30, bottom pair =r_bot = 10.
4. Add four Circles for the wheels on the slot lines, spaced wheel_sp, and a Circle Ø22 at the beam's centre for the X lead screw bearing.

**Why:** every hole that matters lines up with a bought part. Projecting the slots, beam end and nut puts the holes exactly where those parts are, and keeps them there if a part changes.

**What happens:** a fully defined sketch: the outline with two corner groups, four wheel holes wheel_sp = 100 apart, four beam bolt holes, two nut holes and the bearing bore.

### Step 5 · Extrude the plate and add ribs

![Step 5: Extrude the plate and add ribs](img/cast-frame-side-plate/step-05.jpg)

1. Extrude the outline plate_t (10) away from the rail, as a new body named Side plate.
2. Sketch on the plate's outer face: an Offset of the outline inward 6, and a Slot 6 wide across the middle.
3. Extrude the rib sketch 12 with Join.

**Why:** ribs make a thin casting stiff without making it heavy, and they help the metal flow through the mould. Ribs of even thickness cool evenly, which avoids shrinkage cracks.

**What happens:** the plate has a 6 mm rim and a cross rib, 12 mm proud of the outer face.

### Step 6 · Round the corners and mark the machined faces

![Step 6: Round the corners and mark the machined faces](img/cast-frame-side-plate/step-06.jpg)

1. Click Fillet, click Inside corners to pick every rib root at once (group A), and type 3. Add the rib tops as group B, 1.5.
2. Click the plate's inner face, the four wheel boss faces and the bearing bore, then Mark as machined: finish Ra 3.2.
3. Click the bearing bore ▸ Fit: H7 for a 22 mm bearing.
4. Click Hole on the plate's top edge: Tapped M5, 10 deep, for the Y limit-switch bracket.

**Why:** sharp inside corners crack in a casting and trap sand, so castings are rounded inside. Marking machined faces tells HackCAD which faces will be cut afterwards: they need extra metal on the casting, and they're where tolerances belong.

**What happens:** rib roots and tops are rounded. Machined faces show a small finish symbol and a pale green tint; the bore shows Ø22 H7.

## Part 3 · From finished part to casting pattern

### Step 7 · Make a pattern and choose the parting face

![Step 7: Make a pattern and choose the parting face](img/cast-frame-side-plate/step-07.jpg)

1. Select the Side plate ▸ Casting ▸ Make pattern.
2. Set Metal to A356 aluminium and Mould to Green sand.
3. Click the plate's flat inner face as the Parting face. The pull direction arrow points away from it.

**Why:** a pattern is a copy of the part, a little different, that's pressed into sand to leave a cavity. The parting face is where the mould splits; with the flat face on the parting line, the whole pattern sits in one half of the mould and lifts straight out.

**What happens:** a linked Side plate pattern body appears with a print chip, and the History bar gains a Pattern group. The finished plate stays as it was. A state switch appears on the part, Finished · Pattern · As-cast, with each state in its own colour. To change the pattern's shape you edit the finished part; HackCAD blocks direct edits to the pattern and points you there.

### Step 8 · Check and add draft

![Step 8: Check and add draft](img/cast-frame-side-plate/step-08.jpg)

1. Click Draft check. Faces are coloured: green has enough draft, amber has some, red has none. Hover a colour for what it means.
2. Click Add draft to red faces and type 2°.
3. Run Draft check again.

**Why:** walls parallel to the pull direction drag sand with them as the pattern lifts out. A 1–3° taper lets the pattern release cleanly. HackCAD only changes the pattern, never the finished part.

**What happens:** the rim and rib walls turn green, tapering 2° toward the outer face.

### Step 9 · Add machining allowance

![Step 9: Add machining allowance](img/cast-frame-side-plate/step-09.jpg)

1. Click Machining allowance. Every face you marked as machined is listed.
2. Set Allowance to 2 mm.
3. Leave Small holes on Cast solid, drill later (under Ø12).

**Why:** a casting's surface is rough and a little out of place, so faces you'll machine need extra metal to cut back to the finished size. Small holes are left solid because they cast poorly and are quicker to drill.

**What happens:** the inner face and the wheel bosses grow 2 mm; the bolt and wheel holes fill in. The bearing bore shrinks to Ø18 so the boring bar has metal to cut.

### Step 10 · Add shrink allowance and check for cores

![Step 10: Add shrink allowance and check for cores](img/cast-frame-side-plate/step-10.jpg)

1. Click Shrink. The value comes from the metal, with its source shown: A356: 1.3%. The space can set its own measured value instead.
2. Click Core check.
3. HackCAD flags the M5 hole in the top edge and, because it's under Ø20, sets it to Drill after casting. Keep it.

**Why:** metal shrinks as it cools, so the pattern must be slightly bigger than the casting you want. Holes along the pull direction are formed by the sand itself; a hole at right angles to it would need a separate sand core, which is extra work for a small hole.

**What happens:** the pattern grows 1.3% about the parting face: 200 mm becomes 202.6. The flagged hole is filled on the pattern and added to the machining list.

### Step 11 · Print the pattern

![Step 11: Print the pattern](img/cast-frame-side-plate/step-11.jpg)

1. Click the Print tab and choose the Prusa MK4.
2. Orient the pattern parting face down; it fits the bed without splitting.
3. Set Finish note: Sand smooth and seal before moulding.
4. Click Export 3MF.

**Why:** printing the pattern face down gives a flat, accurate parting face and needs no supports. One pattern casts both plates, because the left and right plates are the same part turned round.

**What happens:** a 3MF with the pattern opens in the slicer. The BOM now lists the pattern as print and two side plates as cast.

## Part 4 · Machining the casting

### Step 12 · Set up the job on the as-cast stock

![Step 12: Set up the job on the as-cast stock](img/cast-frame-side-plate/step-12.jpg)

1. Click the CAM tab ▸ Job setup and choose the Industrial mill (generic G-code) profile.
2. Set Stock to As-cast body: the pattern without its shrink, which is what comes out of the sand.
3. Set Workholding to Vise, soft jaws and click the rib side as the face that sits in the jaws.
4. Click the inner face's centre to set the Work zero.

**Why:** a casting isn't a block, so the stock is the casting's real shape, allowance and all. Toolpaths then cut only where there's metal, and the simulation shows exactly how much comes off each face.

**What happens:** the as-cast plate sits in a vise outline with its machined faces 2 mm proud, shown in amber. The line under Workholding says how much of the soft jaws touches the rib face, or what is wrong with the grip. HackCAD cannot measure how hard the vise holds, so pull at the casting before you cut.

### Step 13 · Face, drill, tap and bore

![Step 13: Face, drill, tap and bore](img/cast-frame-side-plate/step-13.jpg)

1. Click Face: the inner face, 1/2 in 3-flute carbide end mill, two passes of 1 mm.
2. Click Drill: pick the hole group; HackCAD adds spot, drill and Tap M5 operations from the hole types.
3. Click Bore: the bearing bore, Helical, to Ø22 H7, finishing with a 0.1 mm spring pass.
4. Click Simulate.

**Why:** every operation reads what the finished part asked for: the face's finish, the holes' thread, the bore's fit. You choose tools and passes; the sizes come from the model.

**What happens:** the simulation removes the allowance and opens the holes. The bore shows Ø22.000 to 22.021 from the H7 fit, and the face reaches Ra 3.2. Post G-code writes the G-code.

## Part 5 · The gantry around it

### Step 14 · Build the gantry as a sub-assembly

![Step 14: Build the gantry as a sub-assembly](img/cast-frame-side-plate/step-14.jpg)

1. Click the Assembly tab ▸ New sub-assembly ▸ name it Gantry.
2. Drag in the Side plate twice. Place the second turned 180° on the right rail (Rotate copy, not Mirror).
3. Add the X beam between them with Fixed joints on the beam's bolt holes, and the V-wheel kits on the wheel holes.
4. Add a Slider joint: the Gantry along the rails, limits 0 to work_y.

**Why:** a big machine is easier to handle as groups of parts. The gantry moves as one, so it's one sub-assembly with one joint. Turning the second plate instead of mirroring it means both plates are the same part, made from the same pattern. If you mirror a cast part instead, HackCAD warns that the copy needs its own pattern.

**What happens:** the gantry rides the rails as one unit. The tree shows Gantry with its parts folded inside; large assemblies stay quick because folded sub-assemblies draw as simplified shapes while you work elsewhere.

### Step 15 · Link the lead screws

![Step 15: Link the lead screws](img/cast-frame-side-plate/step-15.jpg)

1. Click Lead screw in the links menu.
2. Pick the left screw, then its nut on the side plate. Pitch reads 8 mm per turn from the screw.
3. Do the same on the right and tick Drive together.
4. Turn the motor in the panel: the gantry moves 8 mm per turn.

**Why:** a lead screw turns rotation into travel. Linking both sides to one move keeps the gantry square. The panel shows the firmware number: 400 steps per mm at 1/16 microstepping.

**What happens:** turning either screw slides the gantry; the slider joint stops it at the limits.

### Step 16 · Place the electronics

![Step 16: Place the electronics](img/cast-frame-side-plate/step-16.jpg)

1. From the Electronics shelf, place a Controller (FluidNC, 4 axis) and three Stepper driver, external modules on a mounting plate under the machine.
2. Click Wiring, then each motor and its driver; the Y motors go to one axis with two drivers.
3. Choose Cable chain for the gantry's moving cables. The length comes from the travel of the slider joint.

**Why:** wiring a moving machine is mostly about cable lengths and how cables follow the gantry. HackCAD sizes the chain from the travel and gives each cable a length with spare.

**What happens:** a wiring list with seven connections and a cable chain along the left rail.

### Step 17 · Draw the side plate with its fits

![Step 17: Draw the side plate with its fits](img/cast-frame-side-plate/step-17.jpg)

1. Click the Drawing tab ▸ New sheet ▸ pick the Side plate (finished part).
2. Add Front, Top and a Section through the bearing bore.
3. Click Import model dims: machined features first.
4. Check the Casting title block, which fills in both tolerances: Material A356-T6, General tolerance: machined ±0.1, as-cast ±1.

**Why:** the drawing is what you take to the mill. It shows only the finished part, with the fit (Ø22 H7), the finish symbols and the tapped holes, in the Standard dimension style.

**What happens:** a one-sheet PDF with three views, finish symbols on the machined faces and a tolerance note.

### Step 18 · Finish: BOM by process

![Step 18: Finish: BOM by process](img/cast-frame-side-plate/step-18.jpg)

1. Look over the machine in the Assembly tab.
2. Click Print BOM.

**Why:** a scratch-built machine has parts from everywhere. The BOM groups them: print (the pattern), cast (two plates), CNC (the machining job), bought (rails, wheels, screws, motors, electronics).

**What happens:** you get a BOM, the pattern's 3MF, the plate's G-code and drawing, and a wiring list. Change work_y and the rails, screws, chain and BOM update; the side plate doesn't, because its size doesn't depend on the travel.

## Usability review

The three linked states (finished, pattern, as-cast) are this tutorial's main idea, and they only work if members can always tell which one they're looking at. That's the biggest risk. Casting knowledge (draft, shrink, cores) is the second: HackCAD supplies sensible values, but members need to know why they matter.

All of these fixes were adopted. Status gives each one's requirement ID in the design doc and whether this tutorial already shows the fixed behaviour.

| Step | Problem a new member may hit | Severity | Fix | Status |
|---|---|---|---|---|
| 7–12 | Finished part, pattern and as-cast body look alike; members edit the wrong one | High | A state switch on the part (Finished · Pattern · As-cast) with a colour per state; editing the pattern's geometry directly is blocked with a pointer to the finished part | UF-38 · step updated |
| 8 | Draft direction and amount are unfamiliar | High | Draft check explains each colour on hover; a short animation of a pattern lifting out of sand | UF-39 · step updated |
| 10 | Shrink values vary by alloy and foundry | Medium | Shrink comes from a material list with the source shown; the space can set its own measured value | UF-40 · step updated |
| 10 | Core vs drill-later decisions need foundry experience | Medium | Core check states the trade-off in one line and defaults to drill-later for holes under Ø20 | UF-41 · step updated |
| 4 | Projecting slots and beam ends needs the right parts visible | Medium | Project from part lists a part's named features (slots, end holes) to pick from a menu | UF-42 · step updated |
| 12 | Workholding a casting is harder than a block; soft jaws are a guess | Medium | Setup checks clamp contact area on the as-cast shape and warns about thin or rough faces | UF-43 · step updated |
| 14 | Rotate-copy vs Mirror changes how many patterns are needed | Medium | When a mirrored copy of a cast part is made, warn that it needs its own pattern | UF-44 · step updated |
| 13 | Bore, tap and helical are machining terms | Low | Operation names with a one-line explanation; hole types pick their operations automatically | UF-45 · in the app; step unchanged |
| 17 | General tolerances differ for cast and machined faces | Low | Title-block template for castings with both tolerances pre-filled | UF-46 · step updated |

## Screens that worked well

- Mark as machined (step 6) drives three later steps: allowance, CAM operations and the drawing.
- Draft check (step 8) makes a casting rule visible as colours on the part.
- Using the as-cast body as CAM stock (step 12) means toolpaths only cut where there's metal.
- The sub-assembly (step 14) keeps a large machine manageable and moves as one.
