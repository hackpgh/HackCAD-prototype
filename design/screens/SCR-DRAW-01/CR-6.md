---
id: SCR-DRAW-01.CR-6
target: SCR-DRAW-01
kind: correction
version: pending
date: 2026-12-25
issue: "#72"
summary: "as built (#72): hole tables in the window, their tags and point 0,0, and the symbols of callouts"
pins: [definition@0.11.2]
from: 0b1c32145662
to: 8e04c07b47d0
---

## Clauses

@ E6 replace
- Hole table | holes of the chosen view | columns "Hole", "X", "Y", "Size", "Depth"; can be dragged like a view
+ Hole table | holes of the chosen view | columns "Hole", "X", "Y", "Size", "Depth", with the tag of each row beside its hole and "0,0" at the point they are measured from; can be dragged like a view; one that is higher than the sheet goes on beside itself; when the part loses its last hole it says "No holes face this view"
@ E7 edit
~ Properties panel | the selected view, [-dimension-]{+dimension, hole table+} or symbol | scale from the scales of the document's units, hidden lines, tangent edges and reference bodies on or off, label, tolerance
@ I7 edit
~ hover a row of the hole table → its hole [-is-]{+and its tag are+} highlighted, and the [-reverse-]{+reverse; the hint bar of a chosen table says so+}
@ I8 edit
~ D starts Dimension, and Esc takes back the last pick, then ends it; Delete removes the selected [-dimension-]{+dimension, hole table+} or view, but not the last view of a sheet; the sections and details taken from a view go with [-it;-]{+it, and its hole table;+} Ctrl/Cmd+E opens the PDF options (DLG-EXPORT-03)
@ I10 insert after I9
+ Hole table: a chosen view gets its table at once, otherwise click the view; it is placed where there is room and chosen; "No holes face this view", "This view has a hole table already" and that a section, a detail or an isometric view has none are said in the hint bar, and another view can be clicked; Esc ends the tool
@ I11 insert after I10
+ a chosen hole table has the choices "Measure from another point", after which a click on a corner or a round edge of its view becomes 0,0, and then also "Measure from the lower left corner"; when the picked corner is gone, the hint bar says "The corner at 0,0 is gone · The table is measured from where it was"

## Files

(none)
