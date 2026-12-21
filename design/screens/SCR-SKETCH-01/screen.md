---
id: SCR-SKETCH-01
title: Sketch mode
status: active
version: 0.15.11
rev: 18
area: SKETCH
serves: [F-SKT-1, F-SKT-2, F-APP-6 (I1), F-SKT-3 (E5 E6 E14 S2 S9 S11 I5), F-SKT-4 (E7 E8 S3 I6), F-SKT-6 (E9 S6)]
satisfies: [F-SKT-1.AC1, F-SKT-2.AC6, F-SKT-3.AC1, F-SKT-3.AC5, F-SKT-3.AC6, F-SKT-4.AC1, F-SKT-4.AC2, F-SKT-4.AC3, F-SKT-6.AC4, F-SKT-3.AC7, F-SKT-1.AC8, F-SKT-3.AC8, F-SKT-1.AC9, F-SKT-2.AC9]
source: [SRC-41, SRC-38, SRC-16#p3, SRC-16#p9, SRC-16#p12, SRC-16#p33, SRC-18#p6, SRC-18#p7, SRC-18#p18, SRC-18#p19, SRC-20#p7, SRC-37]
maturity: draft
hash: e991a069a878
pins: [definition@0.10.2]
refs: [DLG-SHELL-03, DLG-SKETCH-01, DLG-SKETCH-03, SCR-MODEL-01, SCR-MODEL-04, SCR-SKETCH-02, SCR-SKETCH-03]
---

E1: Sketch toolbar | fixed order: Line, Rectangle, Circle, Arc, Slot, Polygon, Ellipse, Spline, Text, then Project, Offset, Trim, Fillet, Mirror, Sketch pattern, Construction, then Dimension and Constrain ▾ | replaces the Model toolbar while a sketch is open; the active tool is highlighted; Text and Sketch pattern are greyed and say "‹tool› comes in a later version"; every other tool has a tooltip with its name, its key and what it does
E2: Finish sketch button | fixed label with a check mark and a green border | at the right end of the toolbar, apart from the tools; ends the sketch
E3: Sketch canvas | the open sketch, seen straight on, with a grid in project units and the origin marked | click selects, drag moves geometry within its rules, Shift-click adds to the selection
E4: Value field at the cursor | the sizes of the shape being drawn | typing replaces the value, and digits go into the first field that nothing was typed into; Tab moves to the next; Enter accepts; the reason a value cannot be is shown below the fields; they stay clear of the buttons over the canvas; each field is drawn as a field, with a frame, its label before it ("Width", "Sides") and its value selected while the pointer sets it, so that it plainly takes typing; a count such as Sides has small − and + buttons after it, and Up and Down step it by one while the pointer draws (I20)
E5: Constraint glyphs | one per rule, beside its geometry, with the reference guide's symbols, such as — for horizontal, ⊥ for perpendicular and = for equal | hover highlights everything the rule ties together (S11); click selects the rule; while the sketch is small on screen some give way (S9)
E6: Show all / Show dimensions / Show none | three-way toggle in the hint bar, the chosen one with a bar at its foot | filters glyphs and dimension labels in the canvas, never the rules themselves; the marks of rules that fight stay; where the hint bar has no room for these words beside its other parts at their smallest, once E14 has its short form, the buttons say All / Dimensions / None and their tooltips start with their words, which screen readers still hear
E7: Free-motion arrows | the remaining directions of the selected item, one arrow with two heads for each and a curved one for a turn, and none for a size | appear on selecting blue geometry, at most 12 at once with the last selected first; they are not handles and stand clear of marks and size labels
E8: Status bar text | "2 things free: height, position", "Fully defined" or "Two rules disagree" | underlined while something is free; click selects and highlights the free items
E9: Projected geometry | copied edges | long blue dashes with a link mark; takes rules and can be snapped to, cannot be dragged; the hint bar names a selected one with its part, for example "Projected edge 3 of Motor follows the part"
E10: Region shading | closed regions | light fill; hovering one thickens its outline
E11: Hint bar | one sentence for the active tool, or how the one selected shape can still move and what of it is not set yet | for example "Click the centre, then drag the long axis"
E12: From the centre | checkbox in the upper left corner of the canvas, only while Rectangle or Arc is active | the first click is the centre; holding Ctrl does the same
E13: Bodies switch, a small solid box | the member's setting | a 24 × 24 px icon button at the right end of the hint bar, after E6 and the Guided · Standard switch; framed and filled while the bodies are shown, with neither while hidden, also under the pointer (a press fills it); tooltip "Hide bodies: see only the sketch" or "Show bodies: see the sketch on the model"; no key, as plain letters start tools in a sketch
E15: Plane buttons "Top (XY)", "Front (XZ)", "Right (YZ)" | the origin planes | three small buttons in the hint bar after its sentence, only while Sketch waits for a face or plane (I9); hovering or focusing one lights that plane in the view as a face does under the pointer; a click or Enter starts the sketch on it; tooltips "Sketch on the Top plane (XY)" and so on
E14: Hidden marks count | how many marks the zoom leaves out | in the hint bar left of E6, only in S9: "14 marks hidden at this zoom"; tooltip "Zoom in to see them, or select a shape to see its marks"; where the hint bar has no room for the words it says "14 hidden" and the tooltip starts with the words, so it never takes the room of E6
E16: Typing hint | how to use E4 | one line in the small font, the last line of E4 under its fields and the reason line: "Type a value · Tab for the next · Enter to place"; shown whenever E4 shows, until the member has placed three shapes with a typed value, and again after Reset hints (DLG-SHELL-03.E3); in guided mode always
S1: state empty: the sketch has no geometry → grid and origin only; the hint bar reads "Pick a tool and draw your first shape"
S2: state free or defined: while editing → free geometry is blue with open handles, fully defined geometry is ink with solid handles
S3: state fully defined: nothing can move → all geometry is ink and the status bar reads "Fully defined"
S4: state conflict: rules disagree → the items involved are red with a warning triangle, the hint bar reads "Remove one of the rules in red, they fight: ‹rules›", and DLG-SKETCH-03 is open
S5: state crossing: an outline crosses itself → no shading, the crossing is circled, and the hint bar reads "This outline crosses itself here" once no shape is being drawn
S6: state source lost: a projected edge's source is gone → the edge is grey dashed with a broken-link mark; the hint bar reads "1 projected edge lost its source", or the number of edges, and that a right-click repairs it
S7: state face lost: the sketch's face is gone → banner "This sketch lost its face" with the button Pick a new face; the sketch stays editable
S8: state solving failed: the solver finds no solution → the last good geometry stays, and the hint bar reads "That move isn't possible with the rules you have"
S9: state small on screen: the sketch is zoomed out until its marks would crowd → a glyph whose shortest curve is under 36 px on screen, and a size label whose measured length is under 24 px, are left out, and no mark is drawn over another; the marks of rules that fight and of the selected or hovered shapes stay; E14 shows the count; zooming in brings them back at 40 px and 28 px, so they do not flicker at the edge
S10: state bodies hidden: E13 is off → the bodies of every part are gone from the view; the sketch, its grid, its projected geometry and its marks stay; every edit still rebuilds the model behind it; while Project, From part, Pick a new source or the picking of a new face for a lost face is on the bodies show, and they go again when it ends
I1: entry: S, or Sketch, whatever is selected: with one face selected the sketch starts there or offers a plane (DLG-SKETCH-01), otherwise a selection Sketch cannot use (a body, an edge, a corner, a sketch, several faces) is dropped and I9 follows; or double-click a sketch step in the history bar or a sketch drawn in place in the 3D view, or press Enter on a sketch's row, or choose Edit sketch in its right-click menu, in the model tree or the Sketches tab (a double-click on a name there renames it, SCR-MODEL-01.I6)
I2: exit: Finish sketch, or Enter when no tool or field is active; Esc undoes one thing at a time: the typed value, the unfinished shape, the tool, the selection, and then it finishes the sketch; Enter ends a chain of lines, accepts an unfinished shape where the pointer is, or ends the tool, before it finishes the sketch
I3: drawing keys: L Line, R or Q Rectangle, C Circle, A Arc, O Offset, hold T Trim, X Construction, D Dimension
I4: Line: click point to point, and stop with a double-click, Enter, Esc or a click on the first point; drag from the end of a line or arc for a tangent arc
I5: hold Alt while drawing to add no automatic rules; a faint glyph shows each one as it is added
I6: right-click a shape, or an empty place for the whole sketch ▸ Lock position: pins it to the origin, or to a selected projected point; grey with "Already in place" when nothing there can move
I7: rectangle: two corners, or hold Ctrl for centre then corner; selecting the finished rectangle opens SCR-SKETCH-03
I8: hold T and click a piece or drag across several to remove them, with any tool, or use the Trim tool; press Shift after T to extend instead, as Shift and T together are the rule Tangent; what would go is marked first; while something is begun, T says to end it with Esc first
I9: S or Sketch with nothing selected: the three planes are shown, each reaching 10 % beyond the bodies on every side and at least 100 mm across, with E15 in the hint bar; the next click on a flat face or a plane, or a click on E15, starts the sketch there; a face in front of or behind a plane is taken before the plane, so E15 reaches a plane the bodies hide; Esc ends picking
I10: the next point is placed by a click, or where a drag from the last one ends
I11: panning, orbiting, zooming and scrolling keep the unfinished shape, also in Pan and Orbit mode; another tool drops it and keeps what is finished
I12: undo in a chain of lines takes back its last line, and the chain goes on from the end that is left
I13: Spline: click point after point and end with a double-click or Enter, or close it with a click on the first point; without a tool, a double-click on a spline adds a point, and Delete or Backspace takes the selected points away, with anything else selected it says to hold T
I14: Fillet: click a corner, then click how round it becomes or type the radius; the new corner is shown before the click, and the largest radius that fits stands below the field when the typed one does not
I15: Offset: click a line, an arc or a circle, which takes the whole chain, or begin with a selection; then click where the copy goes or type the distance, where a minus turns it to the other side
I16: Mirror: begin with a selection, or click the shapes and press Enter; then click the line to mirror across
I17: Project: click an edge, or a face for all its edges, of any part; what would come is shown first, and what cannot be projected says why; the tool stays on until Esc
I18: right-click a projected edge ▸ Break link: makes it an ordinary shape that is locked in place; for one that lost its source also ▸ Pick a new source, then click the edge it follows from now on
I19: click E13 → hides or shows the bodies at once (S10), keeping the camera, the tool and the selection; the choice is saved for the member and holds for every sketch and project, starting at shown; the Model workspace always shows the bodies
I20: Polygon: click the centre, then a corner; while the corner follows the pointer, Up and Down, or the − and + buttons of E4, change the number of sides by one within 3 to 64 without moving the pointer, and the tool keeps the last count for the next polygon of the same open sketch; after drawing, the number of sides and the width stay changeable in the Polygon section of the panel (SCR-SKETCH-02.E8)
S11: state rule hovered: the pointer rests on a glyph (E5) or a row of SCR-SKETCH-02 → the geometry the rule ties together is drawn 4 px wide in the hover colour over a 12 px halo of the hover colour at 35 % opacity, each point it ties is a 9 px dot of the hover colour ringed in the background colour, and the rest of the sketch, its glyphs and its size labels are drawn at 35 % opacity, except the marks of rules that fight; the rule's glyph and its row are lit together; it ends when the pointer leaves
S12: state final result: the sketch feeds later steps → the view shows the finished part, not the sketch alone, with the Result / At this step switch of SCR-MODEL-04 in the banner; a drag runs each move at once and the rebuild waits until the pointer rests (about 150 ms) or is released, and after a rebuild of over 1 s only on release, with the hint "Large part: it rebuilds when you let go"
A1: free and defined geometry differ by handle shape (open or solid), conflicts by a triangle, and projected geometry by its dashes, so no state relies on colour
A2: every toolbar tool is reachable by Tab and arrow keys and announces its name and key; the status bar text is a live region
A3: with reduce motion set in the OS, the camera cuts to the sketch plane instead of turning
A4: E13 is a toggle button named "Show bodies", announced on or off, reached with Tab after E6; on and off differ by a frame as well as by colour; E14 is read out as part of the status
