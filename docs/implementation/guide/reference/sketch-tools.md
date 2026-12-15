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
| Spline | — | Click through points | For organic curves; Blender remains better for sculpted shapes |
| Text | — | Click, type, pick a font | Becomes outlines you can extrude or engrave |
| Project | — | Click edges or faces of other parts | Copies them into the sketch, linked: they update when the source changes |
| Offset | O | Select curves, type a distance | Adds an Offset dimension; positive is outward |
| Trim | T (hold) | Drag across bits to remove | Extends with Shift |
| Mirror | — | Select items, then a line | Adds Symmetric rules, so both sides stay matched |
| Sketch pattern | — | Select items: linear or circular | For holes on a bolt circle, slats, vents |
| Construction | X | Toggle any item | Dashed helpers: centrelines, reference circles |
| Import DXF / SVG | — | Drop a file on a face | Imported curves are free (blue) until you lock them |
| Finish sketch | Esc | — | Back to the model; a blue dot marks a sketch that's not fully defined |

To start a sketch, click any flat face (of your body or a library part) or a plane ▸ Sketch. The view turns to face it.

Some sketch tools appear only with a project type or tool set:

| Tool | Comes with | How | Notes |
|---|---|---|---|
| Linkage | Motion tool set | Click the crank pivot, then the rocker pivot; type four lengths | Names the linkage type live (crank–rocker, double-rocker) and the swing angle. Make links turns it into bars with pin holes |
| Turning profile | Woodworking | Draw half the outline beside an axis | Revolve makes the part; Plans prints the profile 1:1 as a lathe template |
| Align | Woodworking, Electronics | Select items, pick an edge or centre | Lines up controls or parts in a row with equal spacing |
