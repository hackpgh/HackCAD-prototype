---
title: "Gridfinity-Style Storage Bins"
---
# Tutorial: Gridfinity-Style Storage Bins

*Dec 9, 2026 · Brian Bogovich*

!!! info "Written during UX design"
    This tutorial was written during UX design, before the app existed. It describes the intended behaviour of HackCAD, and screens may differ from the finished app.

[Original tutorial (PDF)](https://github.com/hackpgh/HackCAD-prototype/blob/main/designdocs/HackCAD%20Tutorial%20Gridfinity-Style%20Storage%20Bins.pdf){ target=_blank }

## What you'll build

A modular storage system in the Gridfinity style: a baseplate of 42 mm cells, and bins of any size that drop into it and stack on each other. One parametric bin becomes a whole set (1 × 1 for screws, 2 × 1 with a divider for bits, 3 × 2 for tools), exported in one go and shared with the space.

You start from a blank project. This tutorial is about making one design do many jobs:

- Parameters drive everything: grid size, height units, wall, dividers, magnets on or off.
- Sweeps: the baseplate's stepped edge and the bin's matching foot are one profile swept around a cell.
- Fits between parts: the foot is made from the baseplate's shape with a clearance fit, so they always match.
- A set angle: the label tab's 45° underside prints without supports.
- Variant table and batch export: many sizes from one model, named and exported together.
- Shared template: the finished bin goes into the space's library on the network drive with its settings exposed.

| Item | Detail |
|---|---|
| Project type | 3D print |
| Time | About 1½ hours in HackCAD |
| You'll print | A 3 × 2 baseplate and six bins in four sizes |
| You'll buy | 6 × 2 mm magnets (optional) |
| Before this | Step 1 of any tutorial; the handheld tutorial covers fits in more depth |

!!! note "About the name"
    Gridfinity is an open system by Zack Freedman. This tutorial uses its main dimensions (42 mm grid, 7 mm height unit) so bins work with other Gridfinity parts; check the published spec for exact profile values.

## How to read each step

Each step has a screenshot of the whole HackCAD window. Orange numbered callouts are what you do, in order. Blue is HackCAD showing you a selection, a preview or a value. Below each picture, the numbered list repeats the actions, Why says what the step is for, and What happens says what changes in your model. Dimensions are shown in the Guided style described in the Reference Guide.

## Part 1 · Project and grid parameters

### Step 1 · Create a 3D print project

![Step 1: Create a 3D print project](img/gridfinity-bins/step-01.jpg)

1. Click 3D print.
2. Leave the tool sets off.
3. Type the project name bit-bins.
4. Click Create.

**Why:** bins are printed parts and nothing else, so the 3D print type is all you need: millimetres, your printer's fits, and print plates.

**What happens:** the Model workspace opens empty.

### Step 2 · Set the grid parameters

![Step 2: Set the grid parameters](img/gridfinity-bins/step-02.jpg)

1. Click Parameters.
2. Add the system's fixed sizes: grid = 42, unit_h = 7.
3. Add the bin's settings: units_x = 2, units_y = 1, units_h = 3, wall = 1.2, dividers = 1, magnets = yes.
4. Add the baseplate's size: plate_x = 3, plate_y = 2.

**Why:** a modular system is mostly a set of rules. The fixed sizes keep every bin compatible; the bin settings are the knobs you'll turn in the variant table. magnets is a yes/no parameter that switches a feature on or off. The shared library also has a ready-made Gridfinity parameter set; typing them once here shows where the numbers come from.

**What happens:** ten parameters appear in two groups, System and Bin.

## Part 2 · The baseplate

### Step 3 · Sketch one cell

![Step 3: Sketch one cell](img/gridfinity-bins/step-03.jpg)

1. Click the Top plane ▸ Sketch.
2. Draw a centred Rectangle, grid × grid (42 × 42).
3. In Corners, choose All the same and type =r_cell with 4.

**Why:** the whole system repeats one 42 mm cell. Drawing one cell, then patterning it, keeps every cell identical and lets the grid size change in one place.

**What happens:** a square cell with four equal corners, dimensioned grid = 42 and r_cell = R4 at one corner centre; the other corners show = A.

### Step 4 · Sweep the stepped edge around the cell

![Step 4: Sweep the stepped edge around the cell](img/gridfinity-bins/step-04.jpg)

1. Click Sketch on the Front plane, through the cell's edge.
2. Draw the edge profile: a 45° slope, a short vertical step, and a second 45° slope, 4.65 tall in all. Use Angle dimensions for the slopes: 45°.
3. Click Edge profile: pick the edge sketch as the profile, then click the cell outline's edges. Set Operation Cut from a grid × grid × 5 block.

**Why:** a Gridfinity bin locates on sloped sides, so it drops in and centres itself. Edge profile sweeps one profile along the edges you pick, giving the same slope on every side and around the corners without setting up a sweep path.

**What happens:** one baseplate cell with a stepped, sloped pocket.

### Step 5 · Pattern the cells

![Step 5: Pattern the cells](img/gridfinity-bins/step-05.jpg)

1. Select the cell body ▸ Pattern ▸ Linear, two directions.
2. Set Count plate_x (3) by plate_y (2), Spacing grid.
3. Tick Merge into one body.

**Why:** a baseplate is cells side by side. Counts from parameters mean a bigger plate is one change, and the bed check will tell you if it still fits your printer.

**What happens:** a 126 × 84 mm baseplate. Bed check in the status bar: fits the Prusa MK4 (250 × 210).

## Part 3 · The bin

### Step 6 · Make a foot that fits the cell

![Step 6: Make a foot that fits the cell](img/gridfinity-bins/step-06.jpg)

1. Click Insert ▸ New body ▸ Bin.
2. Click Edge profile again and pick the same profile and cell outline. Set Operation New body and Fit Clearance ( printer.clear, 0.25 mm).
3. Name the result Foot.

**Why:** the foot is the negative of the cell's pocket. Building it from the same profile with a clearance fit means it always drops in, and changes to the profile change both.

**What happens:** a foot block with sloped sides sits in the first cell, 0.25 mm smaller all round. A magnified section opens by itself to show the gap.

### Step 7 · Build the body, then hollow it

![Step 7: Build the body, then hollow it](img/gridfinity-bins/step-07.jpg)

1. Pattern the foot units_x by units_y with spacing grid, joined.
2. Sketch on the feet's top: a rectangle units_x * grid - 0.5 by units_y * grid - 0.5, corners r_cell. Extrude it units_h * unit_h (21), Join.
3. Click Shell: thickness wall, open the top face.

**Why:** heights in Gridfinity come in 7 mm units, so a bin's height is a count. The 0.5 mm smaller outline leaves a gap between neighbouring bins.

**What happens:** a 2 × 1 bin, 83.5 × 41.5 mm and 3 units tall, hollow with 1.2 mm walls.

### Step 8 · Add the stacking lip

![Step 8: Add the stacking lip](img/gridfinity-bins/step-08.jpg)

1. Sketch the lip profile on a plane through the top edge: the baseplate's profile, upside down, inset by wall.
2. Use Edge profile on the top outline with Join.

**Why:** the lip lets another bin stack on top using the same foot. Reusing the baseplate's profile keeps stacking and seating identical.

**What happens:** the top edge gets a lip; a ghost bin above shows it seating.

### Step 9 · Add a label tab at 45°

![Step 9: Add a label tab at 45°](img/gridfinity-bins/step-09.jpg)

1. Sketch on the inside of the back wall: a tab 12 deep across the full width.
2. Extrude 1.2 and Join.
3. Click Chamfer on the tab's lower edge: Distance + angle, 11 and 45°.

**Why:** a flat overhang won't print cleanly. A 45° underside supports itself, so the tab prints without supports. Distance + angle sets the slope you need directly.

**What happens:** a sloped label tab along the back, with 45° shown on an angle dimension.

### Step 10 · Add dividers

![Step 10: Add dividers](img/gridfinity-bins/step-10.jpg)

1. Sketch one divider across the bin's width and Extrude it units_h * unit_h - 2 tall, wall thick.
2. Pattern it Linear, Count dividers, Spacing Fit evenly.

**Why:** dividers turn one bin into compartments. Fit evenly spaces any count across the inside, and dividers = 0 removes them.

**What happens:** one divider splits the bin into two equal compartments.

### Step 11 · Add magnet holes that can switch off

![Step 11: Add magnet holes that can switch off](img/gridfinity-bins/step-11.jpg)

1. Drag Magnet 6 × 2 mm from the Hardware shelf onto a foot's underside in Footprint mode: it cuts a hole with a press fit.
2. Pattern it to all four corners of every foot.
3. In the pattern's panel, set Condition to magnets = yes.

**Why:** some members use magnets, some don't. A feature with a condition turns on or off with a parameter, so one model serves both.

**What happens:** eight press-fit holes under the bin. Set magnets = no and they disappear; the History bar shows the feature greyed out; hover it to see its condition.

## Part 4 · One model, many bins

### Step 12 · Make a variant table

![Step 12: Make a variant table](img/gridfinity-bins/step-12.jpg)

1. Click Parameters ▸ Variants.
2. Tick the columns to vary: units_x, units_y, units_h, dividers, magnets.
3. Add rows: Screws 1×1×3, 0 dividers; Bits 2×1×3, 1 divider; Drivers 3×1×6, 0; Tools 3×2×6, 2 dividers.
4. Set Quantity: 2 Screws, 2 Bits, 1 Drivers, 1 Tools.

**Why:** a variant is a named set of parameter values. The table is a configurator: each row is a bin you can print, without copying the model.

**What happens:** a four-row table with a thumbnail per row. Clicking a row animates the model to those sizes.

### Step 13 · Preview every variant

![Step 13: Preview every variant](img/gridfinity-bins/step-13.jpg)

1. Click Show all in the variant table.
2. Check each preview for red warnings.

**Why:** a size that works at 2 × 1 might fail at 3 × 2, for example a divider too close to a magnet hole. Seeing all variants together finds problems before printing.

**What happens:** four bins appear side by side on the baseplate grid, all green.

### Step 14 · Export all variants at once

![Step 14: Export all variants at once](img/gridfinity-bins/step-14.jpg)

1. Click Export ▸ Batch.
2. Set Format 3MF and build the Name bin-{units_x}x{units_y}x{units_h} with the parameter buttons above the field.
3. Tick Include baseplate and click Export.

**Why:** names built from parameters tell you what each file is without opening it. Batch export writes every variant in one step instead of changing values and exporting by hand.

**What happens:** five files: bin-1x1x3.3mf, bin-2x1x3.3mf, bin-3x1x6.3mf, bin-3x2x6.3mf and baseplate-3x2.3mf.

### Step 15 · Lay out the print plates

![Step 15: Lay out the print plates](img/gridfinity-bins/step-15.jpg)

1. Click the Print tab ▸ Pack variants using the quantities.
2. Check the plates: HackCAD fills the bed and starts a new plate when it's full.

**Why:** six bins and a baseplate don't fit on one bed. Packing by quantity saves arranging parts by hand in the slicer.

**What happens:** three plates for the Prusa MK4; Export 3MF sends them to the slicer as one project.

### Step 16 · Share the bin with the space

![Step 16: Share the bin with the space](img/gridfinity-bins/step-16.jpg)

1. Click Library ▸ Publish as template.
2. Choose HackPGH shared library (the network drive) and the Storage shelf.
3. Tick the parameters members can change: units_x, units_y, units_h, dividers, magnets. Leave grid and unit_h locked.
4. Click Publish.

**Why:** other members can drop a bin into their projects and set its size, without opening your model. Locking the system sizes keeps every shared bin compatible.

**What happens:** Gridfinity bin appears on the Storage shelf for everyone, with five settings and a thumbnail. It shows you as its owner, and other members get a Suggest change button.

## Usability review

This is the shortest tutorial and the one most members will repeat, because everyone needs storage. Its ideas (sweeps, conditional features, variants) are more abstract than the other tutorials' parts, so the risk is members copying the steps without understanding why the model stays flexible.

All of these fixes were adopted. Status gives each one's requirement ID in the design doc and whether this tutorial already shows the fixed behaviour.

| Step | Problem a new member may hit | Severity | Fix | Status |
|---|---|---|---|---|
| 4 | Sketching a profile on a plane through an edge, then sweeping, is a two-tool idea new to most | High | Edge profile tool: sketch the profile once, pick the edges, and HackCAD sweeps it (as used for the coffee table's roundover) | UF-67 · step updated |
| 11 | Conditional features ("Only when") are hidden in a right-click menu | Medium | A Condition row in every feature's panel; greyed features show their condition on hover | UF-68 · step updated |
| 12 | Variant tables look like spreadsheets; members may not see they rebuild the model | Medium | Clicking a row animates the change; a thumbnail per row | UF-69 · step updated |
| 2 | Members won't know the Gridfinity numbers | Medium | A Gridfinity parameter set in the shared library; this tutorial shows where the numbers come from | UF-70 · step updated |
| 6 | The 0.25 mm clearance is invisible at normal zoom | Low | Section view opens automatically after a fit is applied | UF-16 · step updated |
| 14 | Name patterns with braces are unfamiliar | Low | Insert-parameter buttons above the name field | UF-71 · step updated |
| 16 | Members may not know who can edit the shared template | Low | Show owner and a Suggest change button on shared templates | UF-72 · step updated |

## Screens that worked well

- One edge profile (step 4) drives the baseplate, the foot and the stacking lip.
- A fitted foot (step 6) means bins and plates always match, even if the profile changes.
- The variant table and batch export (steps 12–14) turn one model into a labelled set of files.
- Publishing to the shared library (step 16) is the payoff for a makerspace: one member's work becomes everyone's part.
