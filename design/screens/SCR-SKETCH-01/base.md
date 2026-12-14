---
id: SCR-SKETCH-01
title: Sketch mode
status: active
version: 0.1.0
rev: 0
area: SKETCH
serves: [F-SKT-1, F-SKT-2, F-SKT-3 (E5 E6 S2 I5), F-SKT-4 (E7 E8 S3 I6), F-SKT-6 (E9 S6)]
satisfies: [F-SKT-1.AC1, F-SKT-2.AC6, F-SKT-3.AC1, F-SKT-3.AC5, F-SKT-3.AC6, F-SKT-4.AC1, F-SKT-4.AC2, F-SKT-4.AC3, F-SKT-6.AC4]
source: [SRC-16#p3, SRC-16#p9, SRC-16#p12, SRC-16#p33, SRC-18#p6, SRC-18#p7, SRC-18#p18, SRC-18#p19, SRC-20#p7]
maturity: draft
hash: e6c96b1d0929
pins: [definition@0.2.0]
---

E1: Sketch toolbar | fixed order: Line, Rectangle, Circle, Arc, Slot, Polygon, Ellipse, Spline, Text, then Project, Offset, Trim, Fillet, Mirror, Sketch pattern, Construction, then Dimension and Constrain ▾ | replaces the Model toolbar while a sketch is open; the active tool is highlighted
E2: Finish sketch button | fixed label with a check mark and a green border | at the right end of the toolbar, apart from the tools; ends the sketch
E3: Sketch canvas | the open sketch, seen straight on, with a grid in project units and the origin marked | click selects, drag moves geometry within its rules, Shift-click adds to the selection
E4: Value field at the cursor | the sizes of the shape being drawn | typing replaces the value; Tab moves to the next; Enter accepts
E5: Constraint glyphs | one per rule, beside its geometry, with the reference guide's symbols, such as — for horizontal, ⊥ for perpendicular and = for equal | hover highlights everything the rule ties together; click selects the rule
E6: Show all / Show dimensions / Show none | three-way toggle in the hint bar | filters glyphs and dimension labels in the canvas, never the rules themselves
E7: Free-motion arrows | the remaining directions of the selected item | appear on selecting blue geometry; they are not handles
E8: Status bar text | "2 things free: height, position", "Fully defined" or "Two rules disagree" | click highlights the free items
E9: Projected geometry | copied edges | dashed blue with a link mark; snaps and takes rules, cannot be dragged
E10: Region shading | closed regions | light fill; hovering one thickens its outline
E11: Hint bar | one sentence for the active tool | for example "Click the centre, then drag the long axis"
S1: state empty: the sketch has no geometry → grid and origin only; the hint bar reads "Pick a tool and draw your first shape"
S2: state free or defined: while editing → free geometry is blue with open handles, fully defined geometry is ink with solid handles
S3: state fully defined: nothing can move → all geometry is ink and the status bar reads "Fully defined"
S4: state conflict: rules disagree → the items involved are red with a warning triangle, and DLG-SKETCH-03 is open
S5: state crossing: an outline crosses itself → no shading, the crossing is circled, and the hint bar reads "This outline crosses itself here"
S6: state source lost: a projected edge's source is gone → the edge is grey dashed with a broken-link mark; the hint bar reads "1 projected edge lost its source"
S7: state face lost: the sketch's face is gone → banner "This sketch lost its face" with the button Pick a new face; the sketch stays editable
S8: state solving failed: the solver finds no solution → the last good geometry stays, and the hint bar reads "That move isn't possible with the rules you have"
I1: entry: S, or Sketch with a face or plane selected; or double-click a sketch in the history or the model tree
I2: exit: Finish sketch, or Enter when no tool or field is active; Esc first cancels the tool, then clears the selection, and with neither active finishes the sketch
I3: drawing keys: L Line, R or Q Rectangle, C Circle, A Arc, O Offset, hold T Trim, X Construction, D Dimension
I4: Line: click point to point and double-click to stop; drag from an endpoint for a tangent arc
I5: hold Alt while drawing to add no automatic rules; a faint glyph shows each one as it is added
I6: right-click the sketch ▸ Lock position: pins it to the origin, or to a selected projected point
I7: rectangle: two corners, or hold Ctrl for centre then corner; selecting the finished rectangle opens SCR-SKETCH-03
I8: hold T and drag across pieces to remove them; hold Shift as well to extend instead
A1: free and defined geometry differ by handle shape (open or solid), conflicts by a triangle, and projected geometry by its dashes, so no state relies on colour
A2: every toolbar tool is reachable by Tab and arrow keys and announces its name and key; the status bar text is a live region
A3: with reduce motion set in the OS, the camera cuts to the sketch plane instead of turning
<!-- file: prose.md -->
Sketch mode is a mode of the Model workspace, not a separate window. It keeps the shell's regions and changes their contents: the toolbar holds drawing tools, the right panel holds the rules and corners, and the status bar says what is still free.

SRC-18 names R for Rectangle while SRC-16 and SRC-20 name Q; both keys work. Esc and Enter both finish a sketch, as the sources say, once no tool is active.
