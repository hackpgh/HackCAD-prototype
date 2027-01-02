---
title: "Assembly, motion and output"
---
# Assembly, motion and output

## Placing parts

Placing parts, joints, links between joints and motors are built. The rest of this page describe what is planned, unless a section says otherwise.

1. Make the parts in Model, or insert them from the library.
2. Open the tab **Assembly** and choose **Insert**. Every part and sub-assembly of the project is in the list. Insert the same part as often as you need it: when you change it in Model, it changes at every place.
3. Drag a part over the ground. For small steps use the arrow keys, and Page Up and Page Down for height; with Shift the step is a hundred times larger. For exact numbers type the position and the turns in the properties.
4. Choose several parts with Shift and click **New sub-assembly**. They move as one now. Double-click it to change what is in it, and press Esc to close it. **Dissolve** takes it apart again, with every part where it was.
5. **Export assembly** saves it all as one STEP file for other CAD programs.

A dashed box with a triangle is a part that was deleted in Model. Undo brings it back, or choose **Use another part** in the properties.

"Simplified: Gantry" at the corner of the view means that a folded sub-assembly is drawn with fewer triangles while you work on something else. It has no effect on files.

## Seeing what is inside

This works in every workspace with a 3D view, not only in Assembly.

**Displays.** The fifth small button under the view cube shows how the model is drawn. Click it and choose, or use View ▸ Display:

| Display | What you see | Good for |
|---|---|---|
| Shaded | Faces only | A calm picture of the shape |
| Shaded with edges | Faces and the edges you can see | Everyday work; HackCAD starts with it |
| Wireframe | All edges, no faces | Lining things up through the whole model |
| X-ray | Faint faces and all edges | Finding a part inside a housing |

Each workspace keeps its own display until you open another project. Your model and your files stay as they are.

In Wireframe and X-ray you can click what is behind: click once for the front, wait a moment and click the same place again for the next thing behind it. After the last one it starts at the front again. Two quick clicks count as a double-click.

**Parts in front.** Choose a part that is hidden behind others in Model or Assembly, for example in the tree. What stands in front of it turns see-through with dashed edges, and the pill in the lower-right corner says so, such as `2 see-through`; click it for their names. A click through such a part takes the chosen part behind it. Where the chosen part is not behind it, the click takes the see-through part. Press Esc to choose nothing, and all parts are solid again.

## Joints

![The Assembly tab with a joint selected](img/joints.jpg)

This part is built. The picture shows the plan; the panel looks a little different.

A joint says how one part may move against another. It has nothing to do with the wood joints in Model: it cuts nothing.

1. Click **Joint** (M) and pick the type.
2. Click the part that moves, on the edge or the face that it moves along. Then click what it moves on. The part sways once to show you the movement.
3. Type a lowest and a highest limit if you want it to stop somewhere. A parameter works too, such as `=travel`.
4. Press Enter. Now drag the part: it moves only as the joint allows, and what hangs on it comes along.

A part without a joint can be dragged anywhere. One part always stays where it is: the first one, or the one with **Stays still** in its properties.

| Joint | Moves | Settings | Example |
|---|---|---|---|
| Fixed | Not at all | None | Screwed-together parts |
| Slider | Along one line | Lowest and highest travel | Carriage on a rail, drawer |
| Revolute | Around one axis | Lowest and highest turn in degrees, or no limit | Hinge, pan table, wheel |
| Cylindrical | Along and around one axis | Both of these | Shaft in a bushing |
| Planar | Across a face | Limits along, across and for the turn | Part sliding on a table |
| Ball | Any rotation about a point | Limits for tilting sideways, tilting forward and turning | Ball head |

**HackCAD helps you:**

- Drop a part from the library on a placed part, and it is shown in the hole or on the face where it fits. Enter takes it, Tab shows the next place, Esc leaves the part where you dropped it.
- A loose part that touches another one is fixed to it by itself. The list says "added automatically". Drag the part away, or delete the joint, if you don't want it.
- **Make it move**, on a part in Model, brings you straight here with that part picked.
- **Same as first** gives the other chosen parts of the same kind the same joint.
- Two joints that cannot both be true are not added. The panel says which two, and nothing moves.

The list **Joints of the assembly** under the tree has them all. Double-click one to change it, press Delete to take it away.

## Positioning parts

This part is built. A joint says how a part may move; a constraint says where it is: the display in the middle of its window, the button 10 mm from the edge.

1. Click **Position** in Assembly. Click the part you want to put in its place. It is the one that moves.
2. Click what it goes by: another part, an edge, a hole or an opening. A first click on a part takes the whole part; click the same face again if you mean that face.
3. Choose one of the constraints that are shown. **Show all** shows the others and what to select for them.
4. Type a value if it has one, or a formula such as `=gap`, and press Enter.

| Constraint | Example |
|---|---|
| Centre on | The display in its window |
| Concentric | A knob over its hole |
| Distance | A button 10 mm from the edge of the case |
| Align | Two buttons level, or one above the other |
| Equal spacing | Four buttons 14 mm apart, with one value for all |
| Symmetric | The right speaker as the mirror image of the left one |
| Angle | A knob turned by 30° |
| Lock position | A part that must not move any more |

The panel says how far a part is held: **Placed**, **Partly placed** with the ways it can still go, or **Free**. In the view a free part is dashed with the tag "free", and arrows show the ways that are left. The corner of the view counts them all.
Drag a partly placed part, and it moves only along its arrows.

If two constraints cannot both be true, nothing moves. A card names them and lets you choose which one stays. If a part still turns although you want it straight, add an **Angle** of 0°.

When you change the case, the parts follow. If the window they were centred on is gone, the constraint turns red: click **Pick again** and then what it should hold to now.

## Links between joints

This is built, except where a line says otherwise. First give each part that turns or slides its joint. Then choose **Links** in the toolbar, pick the joint that drives and the one that follows it, and click **OK**.

| Link | You choose | Result |
|---|---|---|
| Gear pair | Two joints that turn · Driver teeth · Driven teeth | They turn against each other |
| Belt between two joints | A joint that turns, and one that turns or slides · Driver teeth · Driven teeth or Belt pitch | They turn the same way, or turns become travel |
| Lead screw | The joint of the screw and the slider of the nut · Travel per turn | Turns become travel: mm per turn |
| Rack and pinion | The joint of the pinion and the slider · Driver teeth · Module | Turns become straight travel |

- When a part states its teeth, pitch or module, the panel takes them from there. You can type another number.
- Drag either part in the view and the other goes with it. When one reaches its limit, all stop.
- If the part goes the wrong way, turn on **Reverse direction**.
- **Drive together** turns two screws of a gantry as one.
- **For the firmware** shows the steps per mm or per degree, worked out from the motor's steps and your microstepping.
- If you delete one of the joints, the link stays in the list and says "incomplete". Choose **Repair** to pick another joint.

**Drive a joint.** Right-click a joint in the list and choose **Drive joint**. Drag the **Turn** handle round, as often as you like, or type a value. **Add a motor** gives the joint a speed, taken from the motor part where it states one; **Run** moves everything until you
press **Stop** or Esc, or a limit is reached. Undo takes the whole run back. The N20 gear motor of the library knows its speed without load at 6 V; with a load it turns slower.

**Make a pair of gears.** Choose **Make gears** in the toolbar of Assembly, click a flat face of the part that will carry them, and type how many turns the small gear makes for one of the large one. **OK** adds both gears, ready to turn. One Undo removes them.

- Pick **Fine**, **Medium** or **Coarse**. Medium suits most prints with a 0.4 mm nozzle.
- Teeth are whole, so some ratios are only nearly possible. The panel shows what you asked for and what you get.
- If your shafts are already there, pick them instead of a face. The distance stays, and the panel offers gears that fit.
- Drag the small gear round the large one while the panel is open to choose where it goes.
- To change the pair later, double-click **Gear pair** in the list under the tree and choose **Change the gears**. The same gears get new teeth, and the motor and its holes follow.
- **Drive a gear** puts a motor below. Its shaft fits the gear, and long holes let you push it until the teeth lie well before you tighten the screws.
- **Check mesh** looks at a full turn and tells you where teeth would hit or lose each other.

**Put a motor at the end of a rail.** Drag a motor in Assembly and let it go near the end of a rail. Choose **Belt side**, **Front** or **Back**, drag the two dimensions if you want it elsewhere, and leave **Add pulley GT2 20T** on. The motor stays with the end when the rail gets longer.

**Lay a belt.** Choose **Links**, then **Belt drive**. Click the pulley of the motor, the idler, and the carriage where the belt clamps.

- An open belt shows its loop and the length to buy, with spare for the clamp. A closed loop shows how far to move the idler.
- **Ratio** and the steps per mm are what your firmware needs.
- The panel says when pulleys are out of line, when a part is in the way, and when too few teeth hold the belt.
- HackCAD does not work out the tension. The clamp is a first design that nobody has printed yet, and its two screw holes are yours to make.

### Test how it moves

Choose **Motion** in the Assembly toolbar. Pick a quick test, and it runs at once. Your parts stay where they are: only the picture moves.

| Quick test | Use it to see |
|---|---|
| **Test full travel** | Whether each joint can go from one end to the other, alone and then all together |
| **One turn of motor** | What one turn of a motor does, such as how far a wing flaps |
| **Press buttons** | Whether each button cap in a case reaches the switch under it |
| **Custom** | A movement of your own: type where each joint stands at each time |

- **See any moment.** Press **Play**, or drag the handle under the curves. The arrow keys move it too, and Space plays and pauses.
- **Read how far something goes.** Under **Plot**, pick up to six joints. Each shows its lowest and highest value and the range between.
- **Compare a change.** Change a size, then choose **Run again**. The curve from before stays as a dashed line. Until you run it again, the old result is grey.
- **Find what hits.** The movement stops at the first contact, and the panel names both parts. Click a result to go to its moment. **Show all collisions** looks through the rest.
- **Camera, hand or wall.** Reference parts count too. Switch off **Include reference parts** if they should not.
- **When it gets stuck,** the panel says which joint stops and at what value.

Read the results line with care. **No collisions** means that the whole movement was looked at. **Not checked** means that HackCAD does not know: the check was stopped or off, or a part could not be used. Parts that a joint connects are never
compared with each other, and a graze of less than a millimetre can be missed. HackCAD does not know forces: a mechanism that moves freely here can still jam or be too heavy for its motor.

## Checking

| Tool | What it does |
|---|---|
| Interference | Lists parts that overlap, with the overlap shown in red, and the tightest gap. Fits by design (a press fit, a screw in its thread, an insert) are listed apart, with what they are |
| Section | Slices the view along a plane so you can see inside: lips, sockets, clearances |
| Explode | Spreads parts apart along their joint directions. The slider runs from assembled to exploded; Space plays it while the panel is open. The list below sets the build order |
| Motion | Moves the joints to test them, shows curves over time and looks for collisions on the way. See [Test how it moves](#test-how-it-moves) |
| Measure (M) | Distance, angle or radius between anything you click. Shows as a reference value; nothing changes |
| Reference body | A body marked reference (a camera envelope, a hand, a wall) that's checked for clearance but never made |

## Making it

| Output | From | Gives you |
|---|---|---|
| Print prep | Bodies with the print chip | Plates per printer, colour per filament slot, auto orientation; Export 3MF opens your slicer |
| CAM | Bodies with the CNC chip | Setups, toolpaths, simulation and G-code for your machine profile |
| Drawing | Any body or assembly | Orthographic views with dimensions; PDF, DXF or SVG |
| Export | Any body, a flat face or one sketch | STL, 3MF and STEP of bodies; DXF and SVG of a flat face or a sketch |
| BOM | The whole project | Parts grouped by process chip (print, cut, laser, CNC, cast, bought), with the lengths to cut the wires to buy by colour, and cables and cable chains. Wires of a part you placed more than once count for one, and the list names the part |

**How many of each part?** As many as you placed in Assembly. Draw a leg once and place it four times, and the BOM, the cut list, the lumber order, the sheet layout, the plans and the
laser file all have four legs. As long as you have placed nothing, each part counts once.

- If you forgot to place a part, the lists do not count it and say so: "Not placed in Assembly, not counted: Knob".
- On the Print tab the quantity starts with the number that you placed. Type another one if you want a spare or only a first try; your number stays, and the line below it says how many Assembly needs.

## Process chips

Every body carries one chip. The chip decides which tools apply to it, which exports it goes to and where it appears in the BOM. Click a chip to change it.

| Chip | Colour | Means | Goes to |
|---|---|---|---|
| print | Blue | 3D printed | Print tab, 3MF/STL |
| cut | Amber | Cut from stock in the wood shop | Cut list, plans, lumber order |
| laser | Red | Laser cut or engraved from sheet | DXF/SVG per sheet |
| CNC | Orange | Machined on a CNC | CAM tab, G-code |
| cast | Slate | Cast from a pattern, then machined | Pattern export, CAM for the machined faces |
| bought | Pink | A library part you buy | BOM with links |
| ref | Grey | Reference only: an envelope, an existing machine, a hand | Clearance checks; never made, never in the BOM |

## Workspaces and tool sets

The tabs across the top are workspaces. Model, Assembly, Drawing and CAM are always there. Print appears in 3D print projects, or in any project once a body has the print chip.

A tool set adds a toolbar group and library shelves to a project without changing its type. With a tool set on, a switcher at the left of the Model toolbar (Model · Motion · Electronics) shows which group is showing; it never changes the workspace tab. Pick them on the start screen, or later in Project ▸ Tool sets.

| Tool set | Adds |
|---|---|
| Motion | Linkage (sketch), Make links, Drive, Motion shelf (motors, bearings, servos) |
| Electronics | Mounting plate, Enclosure, Cutout, Reference board, Wiring, Pin map, Design check; Electronics shelf with modules, which are dragged from it |
| CNC toolpaths | The CAM tab's tools in any project type; tool library and machine profiles |

## Type tools

Each project type shows its own tools first. Every tool is still reachable from Search tools in any project.

| Type | Tools |
|---|---|
| Woodworking | Cut from stock, Joinery (dado, rabbet, mortise and tenon, dowel, pocket hole, box joint), Cabinet, Drawers, Edge profile, Inlay, Turning profile; outputs Cut list, Sheet layout, Lumber order, Plans |
| 3D print | Printer, Orient, Colour (per body or face), Text, Supports, Bed check, Pack, Pack variants, Test fit, Export 3MF, Open in slicer |
| Electronics | Board, Place part, Place from case (on the page of a board), Mounting plate, Enclosure, Cutout, Reference board, Wiring, Pin map, Route, Design check; on the page of a board also Via (V), Keep-out area, Add hole, Board to 3D and Mill this board; on a breadboard or other proto board Wire (W), Bridge, Cut strip, Underside, Fit and Back to 3D; later Boss; with the Electronics tool set above |
| Machining | Metal bar (from the shelf Metal stock); Tolerance (with ISO 286 fits), Mark as machined; casting: Make pattern, Shrink, Draft check, Core check, Machining allowance, and the Show switch (Finished, Pattern, As-cast) |
| CAM tab | Job setup, Import copper layers, Add setup, Face, Pocket, Contour, Spot, Drill, Bore, Tap, Countersink, Engrave, V-carve, Relief, Simulate, Post G-code, Setup sheet. Each cut takes the faces that are selected in the view. Depths count from the top of the blank as it lies on the machine; the line under the field also says how deep that is into the part. A setup counts on the blank as the setups before leave it: after facing in setup A, setup B is worked out for the thinner blank and says what has to be cut first. Several cuts that clear a face together count too. When the setup says that the thickness is not certain, measure the blank before you cut. Cuts from the model finds the cuts of a part, and Plan a cut under the job picks bit and speeds. Add setup asks how the blank is turned over, puts two pins into the margin and shows the turn; the outline needs a margin that has room for the pin and the bit. Setup sheet shows how to turn the blank, where the zero is, the bits and the steps; it is printed once the job can be posted. The menu of a setup exports its side as DXF or SVG. Job setup also asks what holds the blank: place your clamps with their numbers, or click the face that sits in the vise. A clamp that stands on a registration pin, or where its hole is drilled, is named. Simulate cuts the blank on the screen and lists what would go wrong; click a problem to see its place, and drag the scrubber to any move. A clean simulation is not a safe cut: read What this simulation does not know. Post G-code writes the files for the machine, or lists everything that is in the way with a button to each place. Dry run stays on until you tick The dry run went well. Stay at the machine for the whole run with the stop within reach: HackCAD does not know how the blank lies, is held and where zero was set. New machine and Finish setup in Job setup ask for what HackCAD must know about a machine, one step at a time, and end with an air-cut test that never starts the spindle; stay at the machine for that one too. Measure the free room around the zero first: at least 30 mm in every direction. A pen in place of the bit draws the square; lay the paper under it at the third stop, and measure after the end. Stop when one of the first three moves, 1 mm each and slow, goes on or goes the wrong way. The test holds at three stops until you press resume: take your hands away before you do. When a machine from the space library fails the test, HackCAD stops it for the other members too, also where they changed it for themselves, and tells you who still has to be told, or that it could not warn them. Until such a test is confirmed, also for the Shapeoko, HackCAD says before each post that nobody has tested the machine. [Import copper layers](../../architecture/board-milling.md) makes the job of a circuit board from SVG or DXF files; Mill this board on the page of a board makes it from a board drawn in HackCAD. Relief makes a [carved body](../../architecture/reliefs.md); HackCAD cannot mill it yet, and the job names it as uncut |
| Drawing tab | New sheet, Add view, Section, Dimension, Import model dims, Finish symbol, Tolerance, Note, Cut list, Export PDF |

## Project-wide tools

| Tool | Where | What it does |
|---|---|---|
| Variants | Parameters ▸ Variants | A table of named parameter sets with a quantity each. Click a row to rebuild at those values; Show all previews every row |
| Only when | Right-click a feature | Turns the feature on or off from a yes/no parameter. Off features show greyed in History |
| Edge profile | Woodworking toolbar, Search | Sketch one profile, pick edges, and it sweeps along them: roundovers, ogees, stacking lips |
| Batch export | Export ▸ Batch | Exports every variant; names use parameters, such as `bin-{units_x}x{units_y}` |
| Publish as template | Library | Puts a part on a shared shelf with chosen parameters editable and the rest locked |
| Publish as sample project | Library | Puts a whole project in the start-screen gallery, with its studies, plates and pin maps |
| Make links | Motion tool set | Builds printable bars from a Linkage sketch: thickness, width, pin fit, stacked layers |
