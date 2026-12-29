---
title: "Sketch tools"
---
# Sketch tools

| Tool | Key | How | Notes |
|---|---|---|---|
| Line | L | Click point to point; double-click, Enter or Esc to stop, or click the first point | Drag from an endpoint to start a tangent arc |
| Rectangle | R | Two corners, or centre then corner (hold Ctrl) | Opens the Corners panel when selected |
| Circle | C | Centre, then radius | A typed diameter becomes a dimension |
| Arc | A | Three points, or centre-start-end (From the centre, or hold Ctrl) | Tangent arc from a line's end with Line |
| Slot | — | Two centres, then width | Width and length dimension automatically |
| Polygon | — | Centre, corner; type sides | Equal sides constrained for you |
| Spline | — | Click through points; double-click or Enter to stop, or click the first point to close it. Later, a double-click on it adds a point and Delete takes one away | For organic curves; Blender remains better for sculpted shapes |
| Text | — | Click where it goes, type, pick a font and a height, Enter | Its outlines can be extruded or engraved. A double-click changes the words. A dashed line under it takes dimensions and turns it. One line of up to 200 characters |
| Project | — | Click edges or faces of other parts | Copies them into the sketch, linked: they update when the source changes |
| Offset | O | Click a curve or select some, then click where the copy goes or type a distance | Adds an Offset dimension; positive is outward, a minus turns it to the other side |
| Trim | T (hold) | Click a piece or drag across several to remove them | Extends with Shift |
| Fillet | — | Click a corner, then type the radius | Rounds the corner and keeps it as a construction point, so sizes to it stay |
| Mirror | — | Select items (Enter when done), then click a line | Adds Symmetric rules, so both sides stay matched |
| Sketch pattern | — | Select shapes, or click them and press Enter: 3 in a row appear. Then set count, spacing, a second direction or a circle in the right panel | For holes on a bolt circle, slats, vents. The count includes the original and can be a parameter. Copies follow the original; right-click one ▸ Break link to the pattern makes it independent |
| Construction | X | Toggle any item | Dashed helpers: centrelines, reference circles |
| DXF / SVG drawing | — | Not a sketch tool: drop the file on a face of a part | Engrave or Inlay opens with it; see [Engrave / emboss](features-and-modifiers.md) |
| Finish sketch | Esc | — | Back to the model; a blue dot marks a sketch that's not fully defined |

To start a sketch, click any flat face (of your body or a library part) or a plane ▸ Sketch. The view turns to face it.

Some sketch tools appear only with a project type or tool set:

| Tool | Comes with | How | Notes |
|---|---|---|---|
| Linkage | Motion tool set | Click the crank pivot, then the rocker pivot; type four lengths | Names the linkage type live (crank–rocker, double-rocker) and the swing angle. Make links turns it into bars with pin holes |
| Turning profile | Woodworking | Draw half the outline beside the centre line of a square blank, with lines and arcs | Revolve leg makes the part, square above a station when you give one; Drawing ▸ Turning template prints the profile 1:1 for the lathe |
| Align | Woodworking, Electronics | Select items, pick an edge or centre | Lines up controls or parts in a row with equal spacing |
