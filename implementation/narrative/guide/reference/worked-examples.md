---
title: "Worked examples"
---
# Worked examples

## Example: corner radii, one at a time and in pairs

A handheld case outline, 240 × 105 mm: gentle 12 mm corners at the top, big 30 mm grip corners at the bottom, and one tighter corner beside a power button. This is the kind of shape where FreeCAD users end up deleting fillets and starting over.

### The Corners panel

![The Corners panel with its corner map, grouping chips and value fields](img/corners-panel.jpg)

Select any closed sketch shape (a rectangle, a polygon, an outline you drew) and the right panel shows Corners:

- A corner map: a small copy of the shape with one button per corner showing its group. In the viewport, each group's radius is dimensioned once at an arc centre (`r_corner = R12`); the group's other corners show = A.
- Grouping chips: All the same · Top / bottom · Left / right · Diagonals · Each its own. Corners in one group share a letter and a colour (A blue, B green) and always keep the same radius.
- Corner type for each group: Round, Chamfer or Sharp. Sharp is the same as radius 0.
- A value field for each group, which takes a number or a parameter name.

Under the hood each group is an equal constraint plus one radius dimension, so the constraint list reads Corners A (top) equal · R = r_corner. You never place those by hand.

### Steps

1. Draw a Rectangle 240 × 105 and Lock position to the origin.
2. With the rectangle selected, choose All the same and type `=r_corner`. HackCAD asks for its value: type 12. All four corners round to 12 and show the letter A.
3. Choose Top / bottom. The top pair stays A at `r_corner`; the bottom pair becomes group B, starting at the same value.
4. In group B's field type `=r_grip` and give it 30. The bottom corners grow to 30; the top ones don't move.
5. Break one corner out: click the top-right corner's button and choose Own value (or Alt-click it). It gets letter C; type 4.
6. Link corners again: Shift-click two corner buttons and choose Make equal. To join a group, drag a corner's button onto another group's letter.

### What you get

![The handheld outline with corner groups A, B and C](img/corner-radii-result.jpg)

| Corner | Group | Value | Changes when |
|---|---|---|---|
| Top-left | A | r_corner = 12 | r_corner changes |
| Top-right | C | 4 | You edit it |
| Bottom-left | B | r_grip = 30 | r_grip changes |
| Bottom-right | B | r_grip = 30 | r_grip changes; always equals bottom-left |

If a radius is too big for its side (two 60 mm corners on a 105 mm side), the corners and the side turn red, and the card offers the largest value that fits: Largest that fits: 52.5.

### The same idea on 3D edges

Fillet and Chamfer on a body use the same grouping. Select edges and they gather into groups with letters; every group has its own value, and Same as links a group to another group or a parameter. That covers "all vertical edges 6, top edge 2" in one feature instead of three.

## Example: a bracket with a set bend angle

An L-bracket that tilts a camera back by 15°: 4 mm thick, legs 40 and 30 mm, an inside angle of 105° and a rounded bend. Angles are where members most often get the "wrong" angle (75° instead of 105°), so HackCAD shows all four choices before you commit.

![The bracket sketch with the four possible angles shown as ghost labels](img/bracket-angle.jpg)

### Steps

1. Click the Right plane ▸ Sketch. Draw the bracket's outline with Line: up the back leg, across the top of the base, then the inside and back. Six lines, closed.
2. Select the two outer lines that meet at the bend and press D. Move the mouse inside the corner. Ghost labels show the four possible angles (105° inside, 255° outside, 75° on either side); the one under the mouse is bold. Click, then type `=bend_angle` and give it 105.
3. Select the two inner lines and press P for Parallel to the outer ones (or use Offset on the outer lines, 4 mm, which adds the parallel rules for you).
4. Dimension the legs: 40 and 30, and the thickness: `=t` = 4.
5. Round the bend: click the inside corner and type `=r_bend` = 3 in the Corners panel. Click the outside corner and type the formula `=r_bend + t`, so the bend stays an even 4 mm thick.
6. Finish sketch ▸ Extrude 30 mm, Symmetric.

Change `bend_angle` to 120 and the bracket re-tilts with the bend still rounded and even.

### Angle rules worth knowing

- An angle dimension always measures the quadrant the mouse was in when you placed it. To switch later, right-click it ▸ Flip to 75° / 255°, and the geometry doesn't jump.
- Angles are typed in degrees. Formulas work: `90 + tilt`.
- Angle to axis (press A with one line selected) measures from horizontal: handy for a ramp or a sloped face.
- An angle and two lengths fully define a corner; if the corner stays blue, the status bar says which is missing (usually its position).

## Bending something that's already flat

For a part that starts as a flat plate (acrylic you'll heat-bend, sheet metal, a printed flexure), use Bend instead of drawing the angle:

| Setting | What it does |
|---|---|
| Bend line | A sketch line on the plate's face: where the fold goes |
| Angle | How far it folds, e.g. 75° to give an inside angle of 105°. The preview labels both |
| Radius | Inside radius of the fold |
| Fixed side | Which half stays put; the other half swings up |
| Flat pattern | Shows the unbent outline, with the bend line, for laser or CNC cutting |
