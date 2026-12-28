---
title: "Assembly, motion and output"
---
# Assembly, motion and output

## Joints

![The Assembly tab with a joint selected](img/joints.jpg)

A joint says how one part may move against another. Click Joint, pick the type, then click the moving part and what it moves on. Until a part has a joint, it's fixed where it sits.

| Joint | Moves | Settings | Example |
|---|---|---|---|
| Fixed | Not at all | Which faces touch | Screwed-together parts |
| Slider | Along one line | Axis · Limits (min, max) | Carriage on a rail, drawer |
| Revolute | Around one axis | Axis · Limits in degrees, or free | Hinge, pan table, wheel |
| Cylindrical | Along and around one axis | Axis · Both limits | Shaft in a bushing |
| Planar | Across a face | Face · Limits | Part sliding on a table |
| Ball | Any rotation about a point | Centre · Cone limit | Ball head |

## Links between joints

| Link | Settings | Result |
|---|---|---|
| Gear pair | Ratio first · Tooth size Fine, Medium or Coarse (module, pressure angle and backlash under More) | Makes both gears with their revolute joints and this link, so they turn together straight away. Mesh check over a full turn |
| Belt drive | Pulley · Idler(s) · Clamp point | Sizes the belt, couples motor turns to a slider: mm per turn |
| Lead screw | Screw · Nut · Pitch | Turns become travel: mm per turn |
| Rack and pinion | Pinion · Rack | Turns become straight travel |

Links show the numbers firmware needs (steps per mm, steps per degree), worked out from the motor's steps and your microstepping.

Drive (right-click a motor or a joint ▸ Drive) turns that joint at a set speed, taken from the motor part. A driven joint is the input for Motion studies.

## Checking

| Tool | What it does |
|---|---|
| Interference | Lists parts that overlap, with the overlap shown in red. Fits by design (a press fit) are listed apart |
| Section | Slices the view along a plane so you can see inside: lips, sockets, clearances |
| Explode | Spreads parts apart along their joint directions. The slider runs from assembled to exploded; Space toggles |
| Motion study | Key joint values over time; Play runs it and checks for collisions at every step. Export as video |
| Measure (M) | Distance, angle or radius between anything you click. Shows as a reference value; nothing changes |
| Reference body | A body marked reference (a camera envelope, a hand, a wall) that's checked for clearance but never made |

## Making it

| Output | From | Gives you |
|---|---|---|
| Print prep | Bodies with the print chip | Plates per printer, colour per filament slot, auto orientation; Export 3MF opens your slicer |
| CAM | Bodies with the CNC chip | Setups, toolpaths, simulation and G-code for your machine profile |
| Drawing | Any body or assembly | Orthographic views with dimensions; PDF, DXF or SVG |
| Export | Any body | STL, 3MF, STEP, DXF of a face, SVG of a face |
| BOM | The whole project | Parts grouped by process chip (print, cut, laser, CNC, cast, bought), with cut lengths and cable lengths |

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
| Electronics | Place module, Mounting plate, Wiring, Pin map, Enclosure, Cable chain, Design check; Electronics shelf |
| CNC toolpaths | The CAM tab's tools in any project type; tool library and machine profiles |

## Type tools

Each project type shows its own tools first. Every tool is still reachable from Search tools in any project.

| Type | Tools |
|---|---|
| Woodworking | Cut from stock, Joinery (dado, rabbet, mortise and tenon, dowel, pocket hole, box joint), Cabinet, Drawers, Edge profile, Inlay, Turning profile; outputs Cut list, Sheet layout, Lumber order, Plans |
| 3D print | Printer, Orient, Colour (per body or face), Text, Supports, Bed check, Pack, Pack variants, Test fit, Export 3MF, Open in slicer |
| Electronics | Board, Place part, Route, Via, Keep-out, Board to 3D, Cutout, Boss; with the Electronics tool set above |
| Machining | Metal bar (from the shelf Metal stock); Tolerance (with ISO 286 fits), Mark as machined; casting: Make pattern, Shrink, Draft check, Core check, Machining allowance, and the Show switch (Finished, Pattern, As-cast) |
| CAM tab | Job setup, Add setup, Face, Pocket, Contour, Drill, Bore, Engrave, V-carve, Simulate, Post G-code, Setup sheet |
| Drawing tab | New sheet, Add view, Section, Dimension, Import model dims, Fit, Finish symbol, Note, Cut list, Export PDF |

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
