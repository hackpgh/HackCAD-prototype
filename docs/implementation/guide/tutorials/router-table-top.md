---
title: "Router Table Top (S3)"
---
# Tutorial: Router Table Top (S3)

*Dec 7, 2026 · Brian Bogovich*

!!! info "Written during UX design"
    This tutorial was written during UX design, before the app existed. It describes the intended behaviour of HackCAD, and screens may differ from the finished app.

[Original tutorial (PDF)](https://github.com/hackpgh/HackCAD-prototype/blob/main/designdocs/HackCAD%20Tutorial%20%E2%80%94%20Router%20Table%20Top%20%28S3%29.pdf){ target=_blank }

## What you will build

You will design and machine a 20 × 14 in benchtop router table top from one piece of 3/4 in MDF, in 23 steps, using all three HackCAD workspaces a woodworker needs: Model, Drawing and CAM.

The finished top has:

- two 3/4 in T-track slots, 3/8 in deep, for a fence;
- a 1 1/2 in opening for the router bit;
- four countersunk #10 screw holes on a 5 1/2 in circle to mount the router base;
- engraved front-to-back rules at both ends of the fence that read the bit-to-fence distance;
- a 7 in recess underneath, so the router sits 3/8 in closer to the work.

## You need

| Item | Detail |
|---|---|
| Software | HackCAD, Woodworking project type, guided mode on |
| Material | 3/4 in MDF, a blank at least 21 × 15 in |
| Machine | Shapeoko 3 XL with its HackPGH profile |
| Bits | 1/4 in flat upcut, 60° V-bit, 1/8 in flat, 90° V-bit |
| Hardware | Two 1/4 in dowel pins, 3/4 in T-track, #10 flat-head screws |
| Time | About 45 minutes in HackCAD; about 50 minutes of machine time (from the simulation) |

## Reading the screenshots

Every screenshot is the complete HackCAD window at the moment of that step. Click a screenshot to see it full size.

- Orange numbered callouts are your actions, in order. The ring marks exactly where to click or type.
- Blue is HackCAD's own highlighting: selections, previews (dashed) and fields waiting for your input.
- The numbered list under each screenshot matches the callouts, then explains why you do it and what happens.
- Values such as the router screw pattern and feeds are examples. Check them against your router and the space's bit presets.

This tutorial is also a design review: every step ends with what a new member might stumble on, collected in the Usability review at the end.

## Part 1 · Start the project and cut the top from stock

In three steps you create a Woodworking project and cut a 20 × 14 in part from a virtual sheet of 3/4 in MDF.

### Step 1 · Create a Woodworking project

![Step 1: Create a Woodworking project](img/router-table-top/step-01.jpg)

1. Click Woodworking.
2. Type the project name router-table-top.
3. Click Create.

**Why:** the project type sets inch fractions, puts wood tools (Cut from stock, Joinery) on the toolbar and opens the library on lumber and sheet goods.

**What happens:** the Model workspace opens empty, with guided mode on.

### Step 2 · Choose your stock

![Step 2: Choose your stock](img/router-table-top/step-02.jpg)

1. In the Library rail, click Sheet goods.
2. On the 3/4 in MDF card, click Use this stock, or drag the card into the viewport.
3. The sheet is placed at the origin.

**Why:** parts in HackCAD are cut from stock, so the thickness is the real 0.75 in and the cut list and CAM stock come out right later.

**What happens:** a 4 × 8 ft MDF sheet appears and Stock: 3/4 in MDF is added to the tree and history.

### Step 3 · Cut the table top from the sheet

![Step 3: Cut the table top from the sheet](img/router-table-top/step-03.jpg)

1. Click Cut from stock.
2. Drag a rectangle from the sheet's corner.
3. Type 20, press Tab, type 14.
4. Name the part Table top, then click OK.

**Why:** the part keeps a link to its sheet and grain direction, which the cut list and CAM both use.

**What happens:** Table top appears in the model tree with a wood chip, and the view switches to 3D. While you drew, the grain arrow showed on the rectangle and Grain read along the 20 in side.

## Part 2 · Model the top

Ten steps add every feature: two slots, the bit opening, the screw holes, the scale, the recess underneath, and a test fit with real T-track.

### Step 4 · Start a sketch on the top face

![Step 4: Start a sketch on the top face](img/router-table-top/step-04.jpg)

1. Click the top face of the board.
2. Press S, or click Sketch.

**Why:** a sketch on a face stays attached to it, so if you change the top's size later the slots move with it.

**What happens:** the camera turns to look straight down, a grid appears in inches, and the toolbar switches to sketch tools.

### Step 5 · Draw the first T-track slot

![Step 5: Draw the first T-track slot](img/router-table-top/step-05.jpg)

1. Click Rectangle (or press Q).
2. Drag from the front edge to the back edge.
3. Type 3/4 for the width, Tab, then 2 1/2 for the distance from the left edge to the slot's centre line.

**Why:** standard T-track is 3/4 in wide. Slot dimensions measure to the centre line, so you type where the track's centre goes, with no arithmetic. Shortcut: drag T-track from the Hardware shelf as a Footprint and it cuts its own slot.

**What happens:** the rectangle snaps to the front and back edges and resizes as you type. One free degree remains until the next step.

### Step 6 · Mirror it to make the second slot

![Step 6: Mirror it to make the second slot](img/router-table-top/step-06.jpg)

1. Click the slot rectangle.
2. Click Mirror.
3. Click the dashed centre line.
4. Press Enter, then click Finish sketch.

**Why:** a mirrored copy stays symmetrical, so resizing the top keeps both slots equally spaced.

**What happens:** a second slot appears on the right; the sketch turns black (fully defined) and the camera returns to 3D.

### Step 7 · Cut the slots 3/8 in deep

![Step 7: Cut the slots 3/8 in deep](img/router-table-top/step-07.jpg)

1. Click one slot region. HackCAD offers Select the matching one too?; click Yes.
2. Press E (Push-pull).
3. Type 3/8 (or drag down).
4. Press Enter.

**Why:** pushing into the board makes a cut, and HackCAD tags it as a pocket so CAM knows how to machine it.

**What happens:** both slots are cut; Pocket: slots appears in the history. The panel confirms 3/8 in of MDF remains under the track.

### Step 8 · Add the router bit opening

![Step 8: Add the router bit opening](img/router-table-top/step-08.jpg)

1. Click Hole (or press H).
2. Click the top face near the middle.
3. Type X 10, Y 6 for the exact centre.
4. Set diameter 1 1/2, depth Through, and click OK.

**Why:** the opening is where the bit comes through; 1 1/2 in suits most bits and common insert rings.

**What happens:** a through hole appears and is tagged Profile, inside for CAM.

### Step 9 · Add the router mounting holes

![Step 9: Add the router mounting holes](img/router-table-top/step-09.jpg)

1. Set Type to Countersink.
2. Set Pattern to your router. The list has the router bases of the library and the plates you measured. If yours is missing, use Measure from my plate on the shelf Router bases first. The base used here has 4 holes on a 5 1/2 in bolt circle.
3. The size is now the one of the base's screw. Choose another size, here #10, if you use other screws.
4. Click the edge of the bit opening so the pattern centres on it.
5. Click OK.

**Why:** countersinks let the screw heads sit below the surface so work slides over them. The pattern stays centred if you move the opening.

**What happens:** four countersunk holes appear at 45°. The pattern comes from your router's library entry, so it matches its base.

### Step 10 · Engrave a fence scale

![Step 10: Engrave a fence scale](img/router-table-top/step-10.jpg)

1. Click Engrave, set Source to Scale and Preset to Fence scale.
2. Click the round edge of the bit opening; zero lines up with its centre.
3. Set Rules apart to the length of your fence, or leave it empty: the rules then stand as far apart as the face lets them, 24 in at most.
4. Click OK.

**Why:** the fence moves front to back, so the number you need is the distance from the bit to the fence. Rules at both ends of the fence read that distance directly and show whether the fence is square to the bit.

**What happens:** two rules, 7 1/2 in long, are added behind the bit with ticks every 1/4 in and numbers every inch, 0.02 in deep. They run from front to back. The grey fence is a reference only. Turn on Left-right rule if you also want a scale along the fence.

### Step 11 · Sketch the recess on the bottom

![Step 11: Sketch the recess on the bottom](img/router-table-top/step-11.jpg)

1. Click Bottom on the view cube.
2. Click the bottom face and press S.
3. Click Circle (C).
4. Click the projected centre of the bit opening, then type 7.

**Why:** the recess thins the top where the router mounts, so bits reach 3/8 in higher.

**What happens:** the view is labelled Bottom (flipped on X), with a front/back marker; the top's features show as faint ghosts and hidden slots dashed; a 7 in circle is centred under the opening.

### Step 12 · Cut the recess

![Step 12: Cut the recess](img/router-table-top/step-12.jpg)

1. Click inside the circle.
2. Press E and type 3/8.
3. Press Enter.

**Why:** 3/8 in deep leaves 3/8 in of MDF for the router's screws to bite into.

**What happens:** the recess is cut; because it is on the bottom, CAM will plan a flipped setup for it.

### Step 13 · Test-fit the T-track

![Step 13: Test-fit the T-track](img/router-table-top/step-13.jpg)

1. In the Library, click the Hardware shelf.
2. Drag T-track 3/4 in onto the left slot.
3. It snaps into the slot.
4. Check Insert as is Reference.
5. Read the test fit.

**Why:** a reference part checks that real hardware fits without becoming part of the cut or the exports.

**What happens:** the track sits in the slot with 0.01 in clearance each side and flush with the top.

## Part 3 · Shop drawing and PDF

Two steps turn the model into a printed, dimensioned plan with a cut list, for the bench and for anyone building another top.

### Step 14 · Open the drawing and add a section

![Step 14: Open the drawing and add a section](img/router-table-top/step-14.jpg)

1. Click the Drawing tab.
2. Click Section.
3. Drag across the top view through the bit opening.

**Why:** the top view cannot show depths; a section through the opening shows the slot depth and the recess at once.

**What happens:** HackCAD has already placed top, bottom and isometric views on a Letter sheet; Section A-A is added below them.

### Step 15 · Dimension the sheet and export a PDF

![Step 15: Dimension the sheet and export a PDF](img/router-table-top/step-15.jpg)

1. Click Import model dims.
2. In the Model workspace, click Cut list and check it.
3. Check the title block.
4. Click Export (or Ctrl+E).

**Why:** imported dimensions are the ones you typed while modelling, so the plan matches the model exactly.

**What happens:** six dimensions and callouts are placed without overlaps, the cut list shows one 20 × 14 in part from one sheet, and a true-scale (1:4) PDF is saved.

## Part 4 · CAM: from model to machine

Eight steps set up the Shapeoko job, check every operation's bit, add the flipped setup for the bottom recess, simulate, and post two G-code files with a printed setup sheet.

Of this part, the job, its cuts and bits, the flipped setup of step 20 with its registration pins, the simulation of both sides, the G-code and the setup sheet work. No machine has run these files yet. With 1/4 in pins and a 1/4 in bit for the outline, take a margin of 0.658 in or more; with less the outline gets no path and says so. The pictures show the design; the app looks a little different.

### Step 16 · Create the CAM job

![Step 16: Create the CAM job](img/router-table-top/step-16.jpg)

1. Click the CAM tab.
2. Click Job setup.
3. Leave Machine at Shapeoko 3 XL.
4. Leave Stock at Part + margin with 1/2 in (a 21 × 15 in blank).
5. Leave Zero at the top, front-left corner.
6. Click Create job.

**Why:** the margin leaves room for tabs that hold the part during the final outline cut; zero is where you will touch off the bit on the real blank. Hover Zero or Stock margin for a one-line explanation; zero shows as a marker on the stock.

**What happens:** HackCAD checks the blank fits the machine's travel and creates Setup A. The setup is empty for now.

### Step 17 · Review the operations and the pocket's bit

![Step 17: Review the operations and the pocket's bit](img/router-table-top/step-17.jpg)

1. Review the operation list: five were made from your model.
2. Read the recommended bit: 1/4 in flat upcut, from drawer B3 in the space library.
3. Leave the feeds on Normal (the numbers show beside it), then click Use this tool.

**Why:** recommendations come from what the slot needs (width, corner radius, depth) and the bits HackPGH actually owns.

**What happens:** toolpaths appear in both slots as blue lines.

### Step 18 · Check the engraving bit

![Step 18: Check the engraving bit](img/router-table-top/step-18.jpg)

1. Click 5 Engrave · fence scale.
2. Check the path follows every tick on both rules.
3. Click Use this tool for the 60° V-bit.

**Why:** fine 0.02 in lines need a pointed bit; a flat bit would leave wide, blunt grooves.

**What happens:** the scale's toolpath is shown on the top view; dotted lines are moves above the stock.

### Step 19 · Resolve the missing countersink bit

![Step 19: Resolve the missing countersink bit](img/router-table-top/step-19.jpg)

1. Click 4 Countersink · screws.
2. The four screw holes are highlighted.
3. Read the amber warning: there is no 82° countersink in the space library.
4. Click Use 90° V-bit, or Add T4 if you own one.

**Why:** #10 flat-head screws are made for 82°; a 90° V-bit works but leaves the head about 0.01 in proud.

**What happens:** the operation switches to T5, the 90° V-bit, and the warning clears.

### Step 20 · Add the flipped setup for the bottom

![Step 20: Add the flipped setup for the bottom](img/router-table-top/step-20.jpg)

1. Click Add setup.
2. Set Flip to On X axis.
3. Note the two registration pins in the margin.
4. See the new operations in both setups.

**Why:** pins drilled through the margin into the spoilboard put the flipped blank back in exactly the same place.

**What happens:** Setup A gains a first operation (drill pin holes); Setup B gets the recess pocket and the outline cut with tabs, run last. A short animation shows the blank flipping on X, a check confirms the pin holes line up, and the flip direction is printed on the setup sheet.

### Step 21 · Simulate both setups

![Step 21: Simulate both setups](img/router-table-top/step-21.jpg)

1. Click Simulate.
2. Drag the scrubber to watch any part of the cut.
3. Click a problem in the list to see its place, repair it and simulate again until no problem is left.
4. Read What this simulation does not know. Place your clamps in Job setup first, or the simulation cannot keep the bit away from them.

**Why:** the simulation is the preview for CAM: problems such as gouges or uncut material show here, not on the machine.

**What happens:** the run time of each setup is shown. How long your machine really takes was not measured yet.

### Step 22 · Post the G-code

![Step 22: Post the G-code](img/router-table-top/step-22.jpg)

1. Click Post G-code. If something is in the way, use the button beside each reason, then come back.
2. Check there are two files, one per setup.
3. Read the header: stock, zero, tools and the flip are listed. Dry run is on, because this is your first job on the Shapeoko.
4. Click Save files.
5. Run the dry run at the machine, with the router off, and watch it to the end. Also try whether you can set Z where the file stops for the next bit.
6. Come back, tick The dry run went well, and save the files that cut.

**Why:** one file per setup matches what you do at the machine: run A, flip, run B.

**What happens:** both files are saved, in the CNC folder of the space if it has one. HackCAD has compared them with the simulation. It does not know how your blank lies and is held: stay at the machine for the whole run, with the stop within reach.

### Step 23 · Print the setup sheet

![Step 23: Print the setup sheet](img/router-table-top/step-23.jpg)

1. Click Setup sheet.
2. Read the steps that explain the flip.
3. Click Print.

**Why:** the sheet travels to the machine with the files, so the flip is done the same way every time.

**What happens:** a one-page sheet prints with both setups, the step order, the bits and their drawers, and a safety check.

## Usability review

Walking the full flow as a new member surfaced five high-severity problems. Most cluster where woodworking meets CAM (step 20's flip and step 16's zero) and where members must supply real-world measurements (router base pattern, centre offsets).

The biggest single win: let T-track from the library be inserted as a Footprint, cutting its own correctly sized slot. That would replace steps 5–7 and 13 with one drag, and remove the offset arithmetic in step 5.

All of these fixes were adopted. Status gives each one's requirement ID in the design doc and whether this tutorial already shows the fixed behaviour.

| Step | Problem a new member may hit | Severity | Fix | Status |
|---|---|---|---|---|
| 5 | Placing a slot by its edge (2 1/8 in) needs arithmetic; woodworkers think in centre lines | High | Dimension to a slot's centre by default; Footprint T-track (above) | UF-23 · step updated |
| 9 | Members must know their router's screw pattern; a wrong guess ruins the top | High | Library of router bases and insert plates by model; "measure from my plate" helper | UF-24 · step updated |
| 11 | The bottom view swaps left and right, which is disorienting | High | Label the view "Bottom (flipped on X)", show a front/back marker, ghost the top features | UF-25 · step updated |
| 16 | "Zero" and "stock margin" are new ideas for most woodworkers | High | One-line glossary in the panel; zero shown as a photo-style marker on the stock; repeated on the setup sheet | UF-26 · step updated |
| 20 | Flip axis (X or Y) and registration pins are easy to get wrong at the machine | High | Short flip animation in the panel; a test-fit check that pin holes line up; flip direction printed on the setup sheet | UF-27 · step updated |
| 2 | Dragging stock into the viewport is not obvious to first-time users | Medium | Add a "Use this stock" button on each card; double-click also works | UF-28 · step updated |
| 3 | "Grain: Along width" is ambiguous before the part exists | Medium | Show the grain arrow live on the rectangle; name the option by edge ("along the 20 in side") | UF-29 · step updated |
| 7 | Novices may push-pull one slot and forget the other | Medium | Hint offers "Select the matching slot too?" when identical regions exist | UF-30 · step updated |
| 10 | A generic scale tool lets members run the rule left to right, which does not measure bit-to-fence distance | Medium | Fence scale preset: rules front to back at both fence ends, zero at the bit, numbers readable from the front; left-right rule optional | UF-31 · step updated |
| 17 | Novices cannot judge feeds and speeds | Medium | Plain presets (gentle, normal, fast) mapped to numbers; numbers stay visible | UF-32 · step updated |
| 19 | The missing-bit choice needs expertise | Medium | Show the consequence visually (head 0.01 in proud) and suggest the safe default | UF-33 · in the app; step unchanged |
| 22 | Dry run is off by default, so a first-time file goes straight to cutting | Medium | Dry run on by default for a member's first job on each machine | UF-34 · step updated |
| 6 | "Mirror" is unfamiliar wording for some members | Low | Tooltip and guided text say "make a matching copy on the other side" | UF-35 · in the app; step unchanged |
| 14 | Members may not think to add a section view | Low | Suggest a section when a part has hidden depths | UF-36 · in the app; step unchanged |
| 19–22 | Tool numbers jump from T4 to T5 after the substitution | Low | Renumber tools in the job after a change | UF-37 · in the app; step unchanged |

## Screens that worked well

- Operations appearing automatically from model features (step 17) removes the hardest CAM setup work.
- The cut list and title block filled from the model (step 15) need no re-typing.
- The setup sheet (step 23) carries the whole procedure to the machine on one page.
