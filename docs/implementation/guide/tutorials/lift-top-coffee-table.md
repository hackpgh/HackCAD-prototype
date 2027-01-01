---
title: "Lift-Top Coffee Table"
---
# Tutorial: Lift-Top Coffee Table

*Dec 9, 2026 · Brian Bogovich*

!!! info "Written during UX design"
    This tutorial was written during UX design, before the app existed. It describes the intended behaviour of HackCAD, and screens may differ from the finished app.

[Original tutorial (PDF)](https://github.com/hackpgh/HackCAD-prototype/blob/main/designdocs/HackCAD%20Tutorial%20Lift-Top%20Coffee%20Table.pdf){ target=_blank }

## What you'll build

A walnut coffee table with turned maple legs and a lift-up top. The front of the top rises on spring-assisted hardware to laptop height. A maple compass-rose inlay, routed on the CNC, sits in the centre of the lift panel.

You start from a blank project. The tutorial covers the woodworking side of HackCAD from rough lumber to a printed plan set:

- Lumber, not just shapes: rough boards milled to size, with board feet for the lumber yard.
- Turning: a leg drawn as a half-profile, revolved, and printed as a 1:1 template you hold against the spinning blank.
- Joinery: mortise and tenon joints cut into both parts from one command.
- Bought mechanisms: lift-top hardware from the library, with a check of its springs.
- Decoration: an SVG inlay with a matching pocket and insert, and a realistic wood preview.
- Plans: dimensioned drawings, a cut list and a shopping list.

| Item | Detail |
|---|---|
| Project type | Woodworking, with the CNC toolpaths tool set |
| Time | About 2½ hours in HackCAD; several weekends in the shop |
| Lumber | Walnut 4/4 (top, aprons), maple 12/4 (legs), maple 1/8 in (inlay) |
| You'll turn | Four legs on the lathe, using the printed template |
| You'll machine | The inlay pocket and insert on the Shapeoko 3 XL |
| You'll buy | One pair of lift-top mechanisms, figure-8 table fasteners, screws, finish |
| Before this | The router table tutorial (stock, CNC basics) helps but isn't required |

## How to read each step

Each step has a screenshot of the whole HackCAD window. Orange numbered callouts are what you do, in order. Blue is HackCAD showing you a selection, a preview or a value. Below each picture, the numbered list repeats the actions, Why says what the step is for, and What happens says what changes in your model. Dimensions are shown in the Guided style described in the Reference Guide.

## Part 1 · Project, parameters and lumber

### Step 1 · Create a Woodworking project with CNC toolpaths

![Step 1: Create a Woodworking project with CNC toolpaths](img/lift-top-coffee-table/step-01.jpg)

1. Click Woodworking.
2. Under Add tool sets, turn on CNC toolpaths.
3. Type the project name lift-top-table and keep Inches.
4. Click Create.

**Why:** it's a furniture project, so Woodworking gives you lumber, joinery, cut lists and plans. The CNC tool set is only for the inlay; everything else is cut by hand or on the table saw.

**What happens:** the Model workspace opens empty, with Lumber, Sheet goods and Hardware shelves.

### Step 2 · Set the table's main sizes

![Step 2: Set the table's main sizes](img/lift-top-coffee-table/step-02.jpg)

1. Click Parameters.
2. Add top_l = 44, top_w = 22 and height = 19.
3. Add leg_sq = 2 1/4 (leg blank size) and apron_h = 4.
4. Add lift_d = 14: how much of the top's depth lifts.

**Why:** these are the numbers you'd write on a napkin sketch. Every part reads them, so a longer table or a taller one is a single change.

**What happens:** six parameters appear in the panel.

### Step 3 · Pick the lumber

![Step 3: Pick the lumber](img/lift-top-coffee-table/step-03.jpg)

1. Click the Lumber shelf.
2. Click Walnut 4/4, rough ▸ Mill to 3/4. Set it as the stock for top and aprons.
3. Click Maple 12/4, rough ▸ Mill to leg_sq square. Set it as the stock for legs.

**Why:** rough lumber is thicker than the finished part. Telling HackCAD the milled size keeps joints right, and the rough size lets it work out how much lumber to buy, in board feet.

**What happens:** two stock entries appear in the Stock list, each showing rough and milled sizes.

## Part 2 · Turned legs

### Step 4 · Place a leg blank

![Step 4: Place a leg blank](img/lift-top-coffee-table/step-04.jpg)

1. Drag Maple 12/4 from the Lumber shelf into the viewport.
2. Set its size to leg_sq × leg_sq × height - 3/4 (18 1/4), standing upright at the front-left corner.
3. Name it Leg.

**Why:** a turned leg starts as a square blank. Keeping the blank as a body lets HackCAD leave part of it square (where the aprons join) and turn the rest.

**What happens:** a square maple blank stands in the corner, tagged cut with its rough size noted.

### Step 5 · Draw the turning profile

![Step 5: Draw the turning profile](img/lift-top-coffee-table/step-05.jpg)

1. Click the blank's front face ▸ Sketch ▸ Turning profile. HackCAD draws the centre line and shows dimensions as diameters.
2. Draw the outline of half the leg with Line and Arc: square to 5 below the top, a bead, a cove, then a taper to the foot. Hold Alt for the taper: without it, a line that is almost parallel to the centre line becomes parallel.
3. Dimension the diameters at each station: bead Ø2, cove Ø1 1/2, taper top Ø1 7/8, ankle Ø1 1/8, foot Ø1 3/8.
4. After each diameter, type the station's distance from the top in the field that follows.

**Why:** a turner thinks in diameters at stations along the blank, measured with callipers. Turning profile mode dimensions half the shape but shows full diameters, so the numbers match what you'll set on the callipers.

**What happens:** a fully defined half-profile with five diameters and their stations, all dimensioned outside the outline. A ghost of the other half shows the whole leg as you sketch.

### Step 6 · Revolve it, keeping the top square

![Step 6: Revolve it, keeping the top square](img/lift-top-coffee-table/step-06.jpg)

1. In the Turning profile panel, set Keep square above to the station 5 below the top.
2. Click Revolve leg.

**Why:** a leg turned from a square blank stays square where the aprons join and is round below. Keep square above does that for you: it revolves the profile and keeps only the material inside both the revolved shape and the blank (an Intersect), so the top stays square for the joinery.

**What happens:** the leg has a square top, a bead and cove, and a tapered foot.

### Step 7 · Print a 1:1 turning template

![Step 7: Print a 1:1 turning template](img/lift-top-coffee-table/step-07.jpg)

1. Open Drawing and click Turning template. The button is there once the project has a turned part; with several, select the leg first.
2. Set Paper to Letter, tiled. The scale is always 1:1.
3. Check the station table: each station's distance from the top and its diameter.
4. Click Print, then Continue, and choose Actual size in the print window.

**Why:** at the lathe you hold a full-size template against the spinning blank to mark stations with a pencil, then cut to each diameter with a parting tool and callipers. Tiled pages tape together into one long template.

**What happens:** a two-page PDF with the full-size profile, station marks and a table of diameters, plus a 1 in check square to confirm the printer didn't scale it. When you click Print, HackCAD reminds you to choose Actual size.

## Part 3 · Frame, joinery and top

### Step 8 · Copy the leg to all four corners

![Step 8: Copy the leg to all four corners](img/lift-top-coffee-table/step-08.jpg)

1. Select the leg ▸ Pattern ▸ Rectangular.
2. Set the centre spacing to top_l - 2 - leg_sq along the length and top_w - 2 - leg_sq across, so the legs' outside faces sit 1 in in from the top's edges.
3. Leave Linked copies on.

**Why:** four identical legs are one leg and three copies. Change the profile and all four change; change top_l and they move apart.

**What happens:** four legs stand at the corners. The cut list counts them as Leg × 4.

### Step 9 · Add aprons with mortise and tenon joints

![Step 9: Add aprons with mortise and tenon joints](img/lift-top-coffee-table/step-09.jpg)

1. Sketch a rectangle between two legs' square tops on the front face, apron_h tall, set back 1/4 from the leg faces, and Extrude it 3/4 as Apron, front. Repeat for the back and sides, or Mirror them.
2. Select an apron and both legs it touches ▸ Joinery. Open the Joint type list and choose Mortise and tenon.
3. Set Tenon 1/4 thick, 1 long, Shoulders all round; tick Apply to all aprons.

**Why:** a mortise and tenon is the strongest common joint for a table frame. The Joinery tool lengthens the apron for the tenon and cuts the matching mortise in the leg at once, sized from the parts and the stock.

**What happens:** eight joints appear; the aprons grow by the tenon length on the cut list, and each leg gets two mortises. The lengthened aprons are highlighted, and their cut-list rows show +1 in tenon.

### Step 10 · Make the top from boards

![Step 10: Make the top from boards](img/lift-top-coffee-table/step-10.jpg)

1. Click Panel from boards: size top_l × top_w, from Walnut 4/4, boards about 5 1/2 wide.
2. In Corners, choose All the same and type =r_top with 1/2.
3. Click Edge profile on the top edge ▸ router bit Roundover 1/4 in from the Hardware shelf.

**Why:** wide tabletops are glued up from narrower boards. HackCAD splits the panel into boards with alternating growth rings, which stays flatter, and lists each board on the cut list. An edge profile is shaped by a real router bit, so you know which bit to use. The panel shows the board ends, so you can see the alternating rings.

**What happens:** a top made of four boards, with rounded corners and a soft rounded edge, sits on the frame.

## Part 4 · The lift-top

### Step 11 · Split the top into fixed and lifting panels

![Step 11: Split the top into fixed and lifting panels](img/lift-top-coffee-table/step-11.jpg)

1. Sketch a line across the top lift_d (14) from the front edge.
2. Click Split and pick the top and the line.
3. Name the parts Lift panel (front) and Fixed panel (back).

**Why:** only the front part of the top lifts. Splitting along a parameter keeps the lifting depth adjustable, and the board joints are re-planned for each panel.

**What happens:** two panels; the cut list now shows boards for each.

### Step 12 · Insert the lift-top hardware

![Step 12: Insert the lift-top hardware](img/lift-top-coffee-table/step-12.jpg)

1. Click the Assembly tab and insert Lift-top mechanism, spring assist from the Hardware shelf twice, one for each side.
2. Join the plate of each to the inside of a side apron, and its upper face to the underside of the lift panel. The panel Lift mechanism shows the mounting rules: set back 1 1/2 in from the front edge.
3. Read the weight bar in the panel: the lift panel's 10.2 lb is below the 14 to 22 lb spring range, so the result is amber, Too light.
4. Click Use Lift-top mechanism, light-duty. Both mechanisms are replaced, and the result turns green.

**Why:** a lift mechanism is bought, not built, but it decides how much room you need inside the frame. The library part carries its mounting rules and its spring range. The two mechanisms in the library are examples with made-up figures: before you buy, compare the weight with the range that the maker of your mechanism states.

**What happens:** two mechanisms sit inside the frame. Amber means the panel is lighter than the spring range, so it would rise a little on its own. The panel suggests the light-duty mechanism, whose range includes the weight; a heavier inlay would also work. The weight is calculated, and what you put on the table later is not counted.

### Step 13 · Lift the top and check clearances

![Step 13: Lift the top and check clearances](img/lift-top-coffee-table/step-13.jpg)

1. Click the Assembly tab and drag the lift panel up; it follows the mechanism's own path.
2. Click Interference with the panel fully up.
3. Read the lifted height: 25 1/4 from the floor.

*Not built yet: a lift mechanism is one rigid part for now, so the panel cannot be dragged along its path. Lift the panel by hand in the shop, with your hands clear, to check the room.*

**Why:** the mechanism's arms swing through the frame. Checking at full lift finds a knee, an apron or a screw in the way before you drill anything.

**What happens:** no overlaps. The panel rises up and forward to laptop height; the reference value (25 1/4) shows its top surface height. While the lift panel is selected, parts in front of the mechanism (here the front apron) turn see-through, with faded colour and dashed edges, so you can see what moves behind them.

## Part 5 · Inlay, appearance and plans

### Step 14 · Add a compass-rose inlay

![Step 14: Add a compass-rose inlay](img/lift-top-coffee-table/step-14.jpg)

1. Click Inlay in the Woodworking tools and drop compass-rose.svg onto the lift panel's top face. It goes to the middle; set Width to 6 in.
2. Set Pocket depth to 1/8 in, and Fit to Standard · 0.005 in. For Insert stock choose Maple 1/8 in. The library has no maple that thin, so add it to the project's stocks first.
3. Hover Minimum inside radius to see the bit that sets it, here 1/16 in from a 1/8 in bit: the largest bit that still reaches every part of this shape. Click OK.

**Why:** an inlay is two parts that must match: a pocket and an insert slightly smaller. HackCAD makes both from one shape and rounds the inside corners to the bit radius, because a round bit can't cut a sharp inside corner.

**What happens:** a pocket appears in the lift panel, and a maple insert body made on the CNC lies in it, with sharp points softened to R1/16. The shape must be closed; an open one is refused with "The shape is not closed." The cut list names the insert below its rows, because it is made on the CNC machine; to have it in the lumber order, set its process to cut.

### Step 15 · Preview the wood

![Step 15: Preview the wood](img/lift-top-coffee-table/step-15.jpg)

1. Click Appearance ▸ Walnut for the top and aprons, Maple for the legs and inlay.
2. Click a board and drag its grain arrow to run lengthwise.
3. Turn on Realistic in the view menu.

**Why:** wood species and grain direction change how a piece looks more than any dimension. The preview helps you choose board arrangement and see the inlay's contrast before you buy lumber.

**What happens:** the table shows walnut and maple with grain running along each board; the cut list records grain direction.

### Step 16 · Make the cut list and lumber order

![Step 16: Make the cut list and lumber order](img/lift-top-coffee-table/step-16.jpg)

1. Click Cut list in the Woodworking tools. A panel opens below the view; click a row to see its parts.
2. Turn on Rough sizes: each part from a rough board gets 1/4 in more thickness and 1 in more length for milling.
3. Click the tab Lumber order: walnut and maple in board feet, plus waste by lumber grade (FAS · 20 %). Choose #1 common or type your own number.
4. Click Save CSV for a spreadsheet, or Print.

**Why:** lumber yards sell rough boards by the board foot. HackCAD works from finished sizes back to rough sizes, then totals what to buy.

**What happens:** a cut list grouped by stock, and an order: Walnut 4/4: 12 bd ft, Maple 12/4: 6 bd ft, Maple 1/8 in: 1 piece 8 × 8 in, once the insert has the process cut. A part that is too large for its stock is named in red.

### Step 17 · Print the plans

![Step 17: Print the plans](img/lift-top-coffee-table/step-17.jpg)

1. Click the Drawing tab ▸ Plan set.
2. Check the sheets: Overall (front, side, top), Exploded, Leg with the turning profile, Joinery details.
3. Click Export PDF.

**Why:** plans are what you take to the shop. The set uses the Standard dimension style, and the leg sheet links to the 1:1 turning template from step 7.

**What happens:** a four-sheet PDF plan set.

### Step 18 · Finish: shopping list

![Step 18: Finish: shopping list](img/lift-top-coffee-table/step-18.jpg)

1. Look over the finished table in the Assembly tab.
2. Click Print BOM.

**Why:** one page for the lumber yard and the hardware store: lumber in board feet, the lift mechanisms, figure-8 fasteners for the fixed panel, screws and finish.

**What happens:** a BOM grouped by cut (lumber), CNC (inlay pocket and insert) and bought (hardware). Change top_l to 48 and every part, the board feet and the plans update.

## Usability review

Woodworkers at HackPGH will find most steps familiar, because they mirror shop practice: stock, stations, joints, board feet. The risks are where HackCAD hides work inside one tool (Joinery, Panel from boards) and where a bought part's rules (lift hardware) depend on numbers members don't think about.

All of these fixes were adopted. Status gives each one's requirement ID in the design doc and whether this tutorial already shows the fixed behaviour.

| Step | Problem a new member may hit | Severity | Fix | Status |
|---|---|---|---|---|
| 12 | Lift mechanisms come in weight ranges; members won't weigh a panel that doesn't exist yet | High | Show the panel's weight live in the mechanism dialog with a green/amber/red range bar, and suggest the right model | UF-47 · step updated |
| 6 | Intersect is an unexpected way to keep the top square | High | Turning profile offers Keep square above with a station, and does the intersect for you | UF-48 · step updated |
| 9 | Joinery changes the parts' lengths; members may not notice tenons on the cut list | Medium | Highlight lengthened parts after Joinery and show "+1 in tenon" on their cut-list rows | UF-49 · step updated |
| 5 | Turning profile shows diameters on a half shape; may confuse newcomers | Medium | A mirrored ghost of the other half while sketching | UF-50 · step updated |
| 10 | Alternating growth rings is jargon | Medium | Board end-grain preview in the panel dialog with a one-line reason | UF-51 · step updated |
| 14 | Inlay fit (0.005) and minimum radius are CNC-specific | Medium | Fit presets: Tight (glue-in), Standard, Loose; explain the radius on hover with the bit picture | UF-52 · step updated |
| 16 | Waste factor varies with lumber grade | Low | Waste preset by grade (FAS, #1 common) | UF-53 · step updated |
| 7 | Printers sometimes scale PDFs | Low | Check square on the template (already included) and a warning on print to choose "actual size" | UF-54 · step updated |

## Screens that worked well

- Diameters at stations (step 5) match the calliper workflow at the lathe.
- The 1:1 template (step 7) turns a CAD model into something you can hold against the work.
- Mortise and tenon from one command (step 9) cuts both parts so they always match.
- Lumber order in board feet (step 16) answers the question members ask first: what do I buy?
