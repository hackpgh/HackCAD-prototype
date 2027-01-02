---
title: "Retro Handheld (S6)"
---
# Tutorial: Retro Handheld (S6)

*Dec 7, 2026 · Brian Bogovich*

!!! info "Written during UX design"
    This tutorial was written during UX design, before the app existed. It describes the intended behaviour of HackCAD, and screens may differ from the finished app.

[Original tutorial (PDF)](https://github.com/hackpgh/HackCAD-prototype/blob/main/designdocs/HackCAD%20Tutorial%20%E2%80%94%20Retro%20Handheld%20%28S6%29.pdf){ target=_blank }

## What you will build

You will design a Switch- or Steam Deck-style handheld for running emulators, in 23 steps: a milled double-sided controller board, an interlocking two-part printed case, and printed button caps. It uses all four HackCAD workspaces.

The finished handheld has:

- a 240 × 105 × 26 mm case with tapered sides and rounded edges, split into a front and back shell that lock together with a lip and groove;
- a bevelled window for a 5 in display;
- a D-pad, ABXY buttons, Start and Select, and an analog thumbstick on a custom board;
- a Raspberry Pi Zero 2 W under the board, USB-C charging, a microSD slot and a power switch on the edges;
- a LiPo battery pocket and four screw bosses with heat-set inserts.

## You need

| Item | Detail |
|---|---|
| Software | HackCAD, Electronics project type, guided mode on |
| Bought parts | Raspberry Pi Zero 2 W, 5 in HDMI display (800 × 480), analog thumbstick, 10 tactile switches, USB-C LiPo charger with 5 V boost, microSD socket, slide switch, LiPo 3.7 V 4000 mAh, ADC module for the stick, 4 × M2.5 heat-set inserts and screws |
| Board stock | Double-sided copper clad, at least 230 × 100 mm |
| Machines | Genmitsu desktop CNC (board), a Prusa or Bambu Lab printer (case and caps) |
| Time | About 75 minutes in HackCAD |

!!! note "Check your parts"
    Part sizes and positions in the screenshots are examples. Check the library's dimensions against the parts you actually bought before cutting.

## Reading the screenshots

Every screenshot is the complete HackCAD window at that step. Click one to see it full size.

- Orange numbered callouts are your actions, in order; the ring marks where to click or type.
- Blue is HackCAD's highlighting: selections, previews (dashed) and fields waiting for input.
- Chips in the tree show how each part is made: CNC (milled), print, or bought.
- The numbered list under each screenshot matches the callouts, then says why and what happens.

## Part 1 · Controller board

Eight steps lay out the board that carries every control, connect it to the Pi, and turn it into a 3D part the case can be built around.

### Step 1 · Create an Electronics project

![Step 1: Create an Electronics project](img/retro-handheld/step-01.jpg)

1. Click Electronics.
2. Type the project name pocket-arcade.
3. Click Create.

**Why:** the Electronics type works in millimetres, puts board tools on the toolbar, and opens the library on boards, controls and power parts.

**What happens:** the Model workspace opens empty.

### Step 2 · Start a board you will draw here

![Step 2: Start a board you will draw here](img/retro-handheld/step-02.jpg)

1. Click Board.
2. Choose Draw a board here.
3. Click Continue.

**Why:** this board will be milled in the space. If you needed a factory-made board, you would link a KiCad file instead and the rest of the tutorial would be the same.

**What happens:** HackCAD switches to a top view with a millimetre grid, ready for the outline.

### Step 2b (alternative) · Link a KiCad board instead

Use this route if your board is designed in KiCad and made by a fab house. The rest of the tutorial is the same; skip the board-drawing and routing steps.

![Step 2b: Link a KiCad board instead](img/retro-handheld/step-02b.jpg)

1. Click Board, choose Link a KiCad file and pick your board file, here pocket-arcade.kicad_pcb. It must be saved by KiCad 9 or 10; from another version, export a STEP file and pick that.
2. Check the violet Linked · KiCad chip: the outline, parts and holes come from KiCad and are read-only here. Read what stands under Not taken from the file.
3. Change the board in KiCad and save. HackCAD reloads it and a banner says what changed, such as two parts moved.
4. Click Make a copy only if you want to edit the board in HackCAD. The copy does not follow KiCad.

**Why:** Keeping the link means the case and its cut-outs follow the board as it changes in KiCad. You never re-import or copy it by hand.

**What happens:** Controller board is added to the tree with a Linked child, and Board (linked) is added to History. The case steps that follow use it like a drawn board.

### Step 3 · Draw the board outline

![Step 3: Draw the board outline](img/retro-handheld/step-03.jpg)

1. Drag a rectangle out from the origin.
2. Type 220, Tab, 88, Tab, 22 for width, height and corner radius.
3. Check Layers is 2 (double-sided).
4. Click OK.

**Why:** rounded corners match the case you will build, so the board drops into the back shell.

**What happens:** Controller board appears in the tree with a CNC chip, since it will be milled.

### Step 4 · Place the controls

![Step 4: Place the controls](img/retro-handheld/step-04.jpg)

1. In the Library, click the Controls shelf.
2. Drag D-pad, ABXY and Analog thumbstick onto the board, plus two switches for Start and Select.
3. Type exact centres when you need them, for example X −92, Y 22 for the stick.
4. Follow the dashed guides so both grips line up.

**Why:** templates place four switches at the right spacing in one drag; guides keep the left and right controls at matching heights. A ghost of the case outline shows around the board while you place them, so you can judge the grips now. The Handheld sample on the start screen has its controls placed, mapped to pins and routed, with a case around them: click it under Samples and choose **Start from this**. It is a different handheld than this one, and nobody has built it yet, so compare it with your parts.

**What happens:** ten switches and the stick are on the board; a warning appears if the stick sits too close to the D-pad.

### Step 5 · Add the Pi and the power parts

![Step 5: Add the Pi and the power parts](img/retro-handheld/step-05.jpg)

1. On the Boards shelf, drag Raspberry Pi Zero 2 W onto the board.
2. Set Side to Bottom (or press F).
3. From the Power shelf, drag the USB-C charger, microSD socket and slide switch to the board edges.

**Why:** the Pi sits under the board, behind the screen. Parts on the edge tell the case where to cut ports later.

**What happens:** the Pi shows dashed (it is on the other side); the edge parts snap to the outline. Later, Make a cable in Wiring turns the wires of the display into a cable with a smallest bend, and Design check looks at its path.

### Step 6 · Map each control to a Pi pin

![Step 6: Map each control to a Pi pin](img/retro-handheld/step-06.jpg)

1. Click Pin map.
2. Choose Preset ▸ Emulator controls, then change any pin you like.
3. The analog stick needs an ADC: HackCAD adds one automatically and connects it over I²C.

**Why:** the Pi has no analog inputs, so HackCAD offers a small ADC module for the stick and connects it over I²C.

**What happens:** blue dashed lines show each connection still to route; the status bar counts them.

### Step 7 · Route the traces

![Step 7: Route the traces](img/retro-handheld/step-07.jpg)

1. Click Route (R).
2. Click a net's pad and press Assist: HackCAD routes that net, pushing traces that are not locked aside. A trace you draw by hand is locked, so it stays where it is until you unlock it. When there is no room, the message names what is in the way.
3. Keep the rules at width 0.6 and clearance 0.4.
4. Click Design check.

**Why:** 0.6 mm traces with 0.4 mm gaps mill cleanly with a 30° V-bit on the space's desktop CNC.

**What happens:** routed traces replace the dashed lines; the design check reports 0 errors and 0 unrouted. To skip steps 4 to 7, pick **Game controller** in Board: a board with the buttons, the stick and the Pi, already connected (without display and power parts). For a board with more than 50 connections, the panel suggests designing it in KiCad and linking it.

### Step 8 · Turn the board into a 3D part

![Step 8: Turn the board into a 3D part](img/retro-handheld/step-08.jpg)

1. Click Board to 3D.
2. Check every part has its real height.
3. Note the Pi under the board.

**Why:** the case is designed around these bodies, so every opening and clearance comes from real parts.

**What happens:** the board becomes a solid with 17 part bodies, ready for the case and for milling.

## Part 2 · The case

Ten steps build the case around the board: an outline, a tapered body, rounded edges, a hollow shell split into two halves that lock together, then every opening, boss, cap and pocket the parts need.

### Step 9 · Sketch the case outline from the board

![Step 9: Sketch the case outline from the board](img/retro-handheld/step-09.jpg)

1. In the tree, right-click Top plane and choose Sketch.
2. Click Offset.
3. Click the board outline.
4. Type 10 and click OK.

**Why:** 10 mm leaves room for a 2 mm wall, the lip and clearance all round. The offset stays linked, so a bigger board grows the case.

**What happens:** a rounded outline 240 × 105 mm surrounds the board.

!!! note "Check this size"
    The board is 88 mm high, so 10 mm on both sides gives 108 mm, not the 105 mm shown here and in the
    picture. HackCAD follows the offset.

### Step 10 · Extrude with a taper

![Step 10: Extrude with a taper](img/retro-handheld/step-10.jpg)

1. Click Extrude (E).
2. Type 26 for the height.
3. Type 3 for the taper.
4. Name the body Case and click OK.

**Why:** a 3° taper leans the sides in toward the screen, like a Steam Deck or Switch, and prints without supports.

**What happens:** a solid, tapered body appears with a print chip in the tree.

### Step 11 · Round the edges

![Step 11: Round the edges](img/retro-handheld/step-11.jpg)

1. Click Fillet (F).
2. Double-click the top edge to select the whole loop.
3. Shift-double-click the bottom edge loop.
4. Set top 6, bottom 4, and click OK.

**Why:** rounded edges are comfortable in the hand and print cleanly; a smaller bottom radius keeps the case stable on a table.

**What happens:** both edge loops round over; each radius stays editable in the history.

### Step 12 · Hollow the case and split it into two shells

![Step 12: Hollow the case and split it into two shells](img/retro-handheld/step-12.jpg)

1. Click Two-part enclosure: it runs Shell, Split and Lip in that order.
2. Set Wall to 2.
3. Set Split at Z 11.
4. Choose Joint Lip and groove with clearance 0.2 (normal).
5. Note the lip on the back shell.

**Why:** a lip on the back shell slides into a groove in the front, so the halves align, hide the seam, and do not rattle. The clearance comes from the printer profile.

**What happens:** Case becomes Front shell and Back shell, both hollow, because the tool shells before it splits; the preview lifts the front so you can see the lip.

### Step 13 · Cut the screen window

![Step 13: Cut the screen window](img/retro-handheld/step-13.jpg)

1. From the Boards shelf, drag **Display panel 5 in, 800 × 480** in as Reference, and put it behind the front shell with the picture towards it.
2. Click Cutout and set it to **Displays**.
3. Choose the display, then click the front shell.
4. Set the chamfer to 1.5 mm, check the preview and click OK.

**Why:** the window shows only the picture, and the chamfer stops the edge shadowing the screen.

**What happens:** the window and its chamfer are cut; they follow the display if you move it. The library knows where the picture is on the panel, so the window lands on the picture and not on the middle of the glass. For a display that isn't listed, **Measure my display** asks for seven calliper readings. No ledge is made to hold the panel: draw one, and compare the sizes with your own panel first.

### Step 14 · Cut the control openings

![Step 14: Cut the control openings](img/retro-handheld/step-14.jpg)

1. Click Cutout. Openings for stands on From board. Click the front shell.
2. Pick each control in the list and type the size and height of its cap. One cap for the whole D-pad is ticked.
3. Keep clearance at cap size + 0.4. A live section through one button shows the switch, cap and opening stack-up as you change it.
4. For the stick, also type its neck, the height it turns at and its full tilt, then check that the opening allows full travel.
5. Check the openings line up with the switches.

**Why:** openings are sized from the caps you will print and the clearance, so buttons move freely without wobbling. Print one opening and one cap first: HackCAD does not know how far a switch moves or how exact your printer is.

**What happens:** 8 openings are cut for the 11 controls, one of them a cross for the D-pad, each with a 0.6 mm chamfer.

### Step 15 · Cut the side ports

![Step 15: Cut the side ports](img/retro-handheld/step-15.jpg)

1. Hide the front shell (H) and select the back shell.
2. Click Cutout, set Openings for to Ports and click the back shell.
3. Check the USB-C opening on the bottom edge.
4. Tick Finger notch on the microSD opening, then check each port and click OK.

**Why:** HackCAD finds parts that meet the walls; the openings follow them if they move.

**What happens:** USB-C, microSD and power switch openings are cut with 1 mm clearance. The microSD opening has a finger notch for pressing the card. Measure the housing of your plug: it is wider than the port and HackCAD does not know it.

### Step 16 · Add screw bosses

![Step 16: Add screw bosses](img/retro-handheld/step-16.jpg)

1. Click Boss.
2. Set From to board mounting holes.
3. Pick an M2.5 screw and a heat-set insert.
4. Check the boss preview.

**Why:** heat-set inserts survive many openings; growing the bosses from the board's holes means each one also holds the board.

**What happens:** four bosses with insert pockets grow from the back shell; counterbored screw holes appear on the back.

### Step 17 · Make the button caps

![Step 17: Make the button caps](img/retro-handheld/step-17.jpg)

1. From the Controls shelf, insert Round cap, D-pad cap and Stick cap.
2. Set Opening to From front shell.
3. Check the flange that keeps each cap inside.

**Why:** caps size themselves from the openings, so they always fit; each cap is its own body and can be its own colour.

**What happens:** six caps are added as print parts.

### Step 18 · Make a battery pocket

![Step 18: Make a battery pocket](img/retro-handheld/step-18.jpg)

1. From the Power shelf, drag LiPo battery onto the floor of the back shell. Measure your battery and type its size.
2. Leave the clearance at 1 mm. The ribs of 4 mm and two strap slots come with it.
3. Click Design check and tick the three points of the battery when they are true.

**Why:** LiPo cells swell over time; a 1 mm gap and ribs hold the cell without pinching it.

**What happens:** ribs and slots are added to the back shell floor; Design check shows the clearance to the board. Its battery checklist asks you to confirm a protected cell, a fuse and no sharp edges near the pocket.

## Part 3 · Check the fit and print

Three steps confirm nothing collides, lay the printed parts out on the plate with their colours, and hand them to your printer's slicer.

### Step 19 · Explode the assembly and check for collisions

![Step 19: Explode the assembly and check for collisions](img/retro-handheld/step-19.jpg)

1. Click the Assembly tab.
2. Click Explode and drag the slider to see the build order.
3. Click Interference: it reports 0 collisions.

**Why:** the exploded view shows the order you will assemble the real parts in, and the interference check catches parts that would not fit before you print anything.

**What happens:** nine bodies are checked; the tightest gap is the 0.2 mm lip, which is intended.

### Step 20 · Prepare the print

![Step 20: Prepare the print](img/retro-handheld/step-20.jpg)

1. Click Printer and pick yours.
2. Click Colour, then click each body and pick a filament slot.
3. Click Orient and compare the orientations side by side; keep the one with flat faces down.
4. Check the bed: everything fits on one plate.

**Why:** each body's slot travels to the slicer, so the front, back and caps print in their own colours without extra setup.

**What happens:** eight bodies are laid out on the plate; a note suggests tree supports under the screen ledge.

### Step 21 · Export 3MF and open the slicer

![Step 21: Export 3MF and open the slicer](img/retro-handheld/step-21.jpg)

1. Check Open with shows your printer's slicer.
2. Click Save and open.

**Why:** 3MF keeps the bodies, plate layout and colour slots together in one file.

**What happens:** HackCAD checks every body is a closed mesh, writes pocket-arcade.3mf, and opens it in Bambu Studio or PrusaSlicer.

## Part 4 · Mill the board and finish

The board is milled on the Genmitsu desktop with the same two-sided method as the router table, then the project summary lists everything to print, mill and buy.

### Step 22 · Mill the double-sided board

![Step 22: Mill the double-sided board](img/retro-handheld/step-22.jpg)

1. On the board, choose Mill this board: the operations are created for you.
2. In the isolation, tick Height map and measure it first (5 × 3 grid). Set Z at the spot that the dialog names, and after every bit change at the same spot again. Touch each point by hand and type its height. HackCAD writes a probing program instead when the profile of the machine has a probe; none that comes with HackCAD does.
3. Note the registration pins for the flip, as in the router table.
4. Click Simulate, then Post G-code.

**Why:** copper clad is never perfectly flat; a height map keeps the shallow isolation cut even across the board.

**What happens:** two setups (top, then flipped bottom) simulate with 0 warnings in about 46 minutes, and two G-code files are written.

### Step 23 · Review the finished handheld and print the BOM

![Step 23: Review the finished handheld and print the BOM](img/retro-handheld/step-23.jpg)

1. Check the finished handheld in the Assembly tab.
2. Click Print BOM: parts are grouped by print, mill and buy.

**Why:** one list tells you what to start on the printer, what to mill, and what to order.

**What happens:** the BOM prints; Build guide can also make a step-by-step PDF from the exploded view.

## Usability review

The case steps hold up well; the risk is concentrated in the electronics. Members must place controls before they can see or hold the shape (step 4), and pin mapping and manual routing (steps 6–7) assume electronics knowledge most makers do not have.

This tutorial deliberately starts from a blank project so it shows how the fitted parts are built: the shell, split, lip, clearances and cutouts. Day to day, most members would not start from scratch. The biggest single win is a sample project gallery in the start screen: finished, fully parametric projects such as a Handheld (Switch-like or Deck-like face, screen size, control positions) that a member opens as a copy and changes. The Handheld sample is in the gallery now: its controller board is pin-mapped and routed, and the outlines of board and case both follow the device face. Traces do not follow controls that move; the design check names what to route again.

All of these fixes were adopted. Status gives each one's requirement ID in the design doc and whether this tutorial already shows the fixed behaviour.

| Step | Problem a new member may hit | Severity | Fix | Status |
|---|---|---|---|---|
| 4 | Controls are placed on a bare board before the case exists, so ergonomics cannot be judged until step 14 | High | Handheld sample project (above); show a ghost of the case outline while placing controls | UF-55 · step updated |
| 6 | Pin map assumes knowledge of GPIO, ADC and I²C | High | Pin map preset for common emulator input setups; add the ADC automatically when an analog part is placed | UF-18 · step updated |
| 7 | Routing 22 connections by hand on two layers is slow and error-prone for novices | High | Route assist for one net at a time with push-and-shove; a pre-routed controller template; point complex boards to KiCad | UF-56 · step updated |
| 13 | Display modules differ; the active area is often off-centre, so the window can miss | High | Library parts carry the active-area offset; a "measure my display" helper with caliper prompts | UF-57 · step updated |
| 5 | The display cable (mini HDMI to the Pi) and its bend radius are not modelled | Medium | Cables as reference parts with bend radius; a cable-path check in assembly | UF-58 · step updated |
| 12 | Splitting before shelling gives two solid halves, a confusing result | Medium | "Two-part enclosure" guided tool that runs shell, split and lip in order | UF-59 · step updated |
| 14 | Cap protrusion depends on switch height and cap stack, not checked until assembly | Medium | Show a live stack-up section through one button while setting clearances | UF-60 · step updated |
| 18 | LiPo safety depends on choices outside the model | Medium | Battery checklist: protected cell, fuse, no sharp edges near the pocket | UF-61 · step updated |
| 20 | Front face down needs supports under the screen ledge; face up marks the visible surface | Medium | Preview surface finish and support for each orientation side by side | UF-62 · step updated |
| 22 | Height-map probing needs a probe wired on the machine; the Genmitsu may not have one | Medium | Machine profile records probe support; fall back to a manual Z-touch routine | UF-63 · step updated |
| 15 | A push-push microSD slot needs a finger notch to press | Low | "Finger notch" option on port cutouts | UF-64 · step updated |
| 19 | Interference is checked at rest only, not with buttons pressed | Low | Button-press motion check in the assembly | UF-65 · in the app; step unchanged |
| — | Electronics and case parts share one long tree | Low | Filter the tree by process chip (CNC, print, bought) | UF-66 · in the app; step unchanged |

## Screens that worked well

- Board to 3D (step 8) drives every opening, port and boss in the case, so nothing has to be measured twice.
- The split with lip and groove (step 12) produces fitted, interlocking parts from one dialog with the printer's clearance.
- Caps sized from their openings (step 17) always fit, and each prints in its own colour.
- The BOM grouped by print, mill and buy (step 23) is the shopping list and the job list in one.
