---
title: "Features and modifiers"
---
# Features and modifiers

Features make solid shape from sketches; modifiers change shape that already exists. Every one shows a live blue preview while you set it, adds a step to the History bar, and accepts parameters in every field. Click a step in the History bar to edit it later; drag the rollback bar to see the model as it was.

## Making shape

![The Model toolbar tools that make shape](img/making-shape.jpg)

| Feature | Settings | Result |
|---|---|---|
| Extrude (E) | Profile · Distance, or To face · Direction: one side, Symmetric, two distances · Start: on the sketch or offset · Taper angle · Operation | Pulls a flat profile straight out into a solid. On a face of a part, a distance with a minus cuts into it and one without joins, until you choose the operation yourself. Taper leans the sides in (+) or out (−) |
| Revolve | Profile · Axis (a line or edge) · Angle (360° or less) · Operation | Spins a profile around an axis: knobs, bushings, turned legs |
| Sweep | Profile · Path · Keep profile upright or follow the path | Pushes a profile along a curve: handles, cable channels |
| Loft | Two or more profiles on different planes · Guide curves | Blends one shape into another: a round-to-square adapter |
| Push / pull | Click a face, drag or type | Moves a face. Recorded as a feature; neighbours follow |
| Insert part | A library part · Position · Settings (length, teeth...) | Adds a real part: rail, motor, screw, board |

Operation (on Extrude, Revolve, Sweep, Loft) decides what the new shape does to bodies it touches:

| Operation | Result |
|---|---|
| New body | A separate part with its own process chip |
| Join | Merges into the body it touches |
| Cut | Removes its shape from the body it touches: pockets, holes, slots |
| Intersect | Keeps only where the shapes overlap |

## Changing shape

![The Model toolbar tools that change shape](img/changing-shape.jpg)

| Modifier | Settings | Result |
|---|---|---|
| Fillet (F) | Edges, gathered into groups A, B, C · Radius per group, a number or a parameter's name · Same as another group · Corners: Standard or Smooth blend | Rounds edges. Edges that meet smoothly are picked together (tangent chain); turn that off to pick one edge. Drag a group's letter in the view onto another to move an edge. Too large a radius turns the edges red and says what would fit |
| Chamfer (C) | Edges in groups · Type: Equal distance, Two distances, or Distance + angle · Flip side per group | Bevels edges. Distance + angle gives, say, a 45° × 1 mm countersink-like edge |
| Shell | Thickness · Faces to open · Inside or outside | Hollows a solid to a wall thickness. Faces you pick are removed, leaving it open |
| Draft | Faces · Angle · Pull direction | Tilts walls so a casting or mould releases. Taper on Extrude does the same when you first make the shape |
| Offset face | Faces · Distance | Thickens or thins just those faces |
| Bend | Bend line · Angle · Radius · Fixed side | Folds a flat plate. Shows the flat pattern for cutting |
| Hole (H) | Type: Simple, Counterbore, Countersink, Tapped, Heat-set insert, Slot · Metric, UNC or UNF · Size from a screw or insert, or Custom · Close, Normal or Loose · Through or a depth · Click a flat face for each hole, then adjust X and Y · Thread: Shown only or Modelled · Slot length and angle | Library sizes: pick M3 and the clearance, head and thread are set; you can type over them. A tapped hole is drilled three pitches deeper than its thread, so the tap has room. Slots let a screw slide, for adjustment. A modelled thread finer than your printer can make turns the preview amber: use a heat-set insert |
| Socket | The part it holds · Depth · Fit | A pocket shaped like another part, with clearance from the fit |
| Fit | A hole or socket · Part that goes in · Slip, Press or Clearance | Sizes the hole from the part plus your printer's or machine's allowance |
| Split | Body · Plane or face · Lip and groove, alignment pins or screw bosses · Clearance | Cuts a body into two parts. Lip and groove makes them interlock |
| Pattern (P) | A body, clicked or selected · Linear (count and spacing, or Fit evenly over a length; Direction 2 for a grid) · Circular (axis X, Y or Z, count, angle) · Merge into one body | Copies a body; the panel says how many ("3 by 2, 6 copies"). Counts can be parameters, so one model makes every size. Changing the original changes every copy. A count of 0 removes the original too. Along path is coming; the API does it already |
| Mirror | A body · Plane: Right, Front or Top with an offset, the middle of the body across X, Y or Z, or a flat face · Keep linked | A matching copy on the other side. Linked copies follow the original; untick Keep linked to keep the copy as it is. A copy of a library part then keeps its holes and stays in the parts list until you delete it. On a mirrored motor mount, Insert › Make this an idler end… turns the motor holes into one slot for the idler bolt |
| Combine | Click the body to keep, then the others · Join, Cut or Intersect · Keep the other bodies | Boolean between bodies of one part. Bodies that do not touch, or touch only on an edge, cannot be joined |
| Engrave / emboss | A face · Text, a drawing file (SVG or DXF), a sketch or a scale · Emboss (raise) or Engrave (sink) with a height or depth | Raises shapes or cuts them in. Follows flat, round and conical faces. Drag it to move it; it snaps to the middle of a flat face. Through cuts a stencil. In the toolbar it is Text (Woodworking and 3D print) and Engrave (Woodworking) |
| Inlay | A closed shape of a sketch, or a drawing file on a face · Pocket depth, Insert stock, Fit | Makes a pocket and an insert that fits it in one step, with corners as round as the bit leaves them |
| Relief | A grayscale picture (PNG, TIFF, or JPEG where it can be read), or a model seen from one side · Width, Maximum depth, Base, High is, Smoothing, Edge fade · on its own or on a flat or round face | Carves the shades as heights into a body of its own: white is high, black is low. An ordinary photo gives light and shadow, not its shape: use a depth picture. 16 bits give the smoothest slopes. Print or export it; [HackCAD cannot mill it yet](../../architecture/reliefs.md) |

## Fits at a glance

| Fit | Gap (typical FDM) | Feels like | Use for |
|---|---|---|---|
| Clearance | +0.3 to 0.5 mm | Drops in, rattles a little | Lids, removable covers, Gridfinity feet |
| Running | +0.2 to 0.3 mm | Turns freely without wobble | Pins and pivots in linkages, hinges |
| Slip | +0.15 to 0.25 mm | Slides in by hand | Rails in sockets, parts you'll take apart |
| Press | −0.05 to +0.05 mm | Needs a push or a vice | Bearings, magnets, dowels |

The exact numbers come from your printer or machine profile (`printer.clear`, `printer.run`, `printer.slip`, `printer.press`). Use Test fit to print a small ring or peg with any fit and tune the profile once.
