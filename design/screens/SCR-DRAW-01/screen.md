---
id: SCR-DRAW-01
title: Drawing workspace
status: active
version: pending
rev: 12
maturity: draft
area: DRAW
serves: [F-DRW-1, F-DRW-2 (E4 E5 S5 I5 I6), F-DRW-3 (E6 I7), F-DRW-4 (E7 E8 S6)]
satisfies: [F-DRW-1.AC1, F-DRW-1.AC3, F-DRW-1.AC4, F-DRW-1.AC5, F-DRW-1.AC6, F-DRW-1.AC8, F-DRW-1.AC9, F-DRW-1.AC10, F-DRW-2.AC1, F-DRW-2.AC2, F-DRW-2.AC4, F-DRW-3.AC1, F-DRW-3.AC3, F-DRW-4.AC1, F-DRW-4.AC2, F-DRW-4.AC4, F-DRW-3.AC4]
source: [SRC-45, SRC-15#p38, SRC-16#p17, SRC-16#p18, SRC-18#p31, SRC-20#p16, SRC-20#p17]
hash: f733a3cfbed7
pins: [definition@0.12.3]
refs: [DLG-EXPORT-03, DLG-WOOD-02, DLG-WOOD-03, SCR-MACH-02, SCR-MACH-04]
---

E1: Sheet | the current sheet | white paper with border, views, dimensions and title block; never drawn in dark mode colours
E2: Sheet list | all sheets | a column on the left of the sheet: thumbnails with names and the paper size; "New sheet" at the end; a sheet's menu has "Delete sheet"
E3: Title block | document and part properties | name, material, scale, units, general tolerance, drawn by, date, sheet 1 of 2; click a cell to edit it
E4: Toolbar | — | "Add view", "Section", "Detail", "Dimension", "Import model dims", "Hole table", "Finish symbol", "Tolerance", "Note", "Cut list", "Export PDF"; "Plan set" (DLG-WOOD-03) in a project whose type or tool set has the plans, as Woodworking; and "Turning template" (DLG-WOOD-02) while the project has a turned part
E5: Suggestion line | hint bar | "This part has hidden depths" with the buttons "Add a section", which starts Section with a line through the largest of them, and "Not on this sheet", after which the sheet does not say it again
E6: Hole table | holes of the chosen view | columns "Hole", "X", "Y", "Size", "Depth", with the tag of each row beside its hole and "0,0" at the point they are measured from; can be dragged like a view; a hole keeps its tag while its size stays, and a tag is never given twice; one that is higher than the sheet goes on beside itself; when the part loses its last hole it says "No holes face this view"
E7: Properties panel | the selected view, dimension, hole table or symbol | scale from the scales of the document's units, hidden lines, tangent edges and reference bodies on or off, label; the tolerance of a dimension as in SCR-MACH-02, or for one from the model "Tolerance in the model…"; for a finish symbol, and while its tool is on, the finish as in SCR-MACH-04
E8: Tolerance panel | the picked face or the chosen frame | the name of the face with "Use as datum", or "This is datum A"; a picture button per characteristic with its name ("Flatness", "Position"), and one that does not suit the face says why; a sentence that says what the chosen one asks for; value; "Datums" with a list each for "First datum", "Second datum" and "Third datum", as many as the characteristic takes
S1: state no sheets: → "No drawings yet · Click New sheet to draw a part"
S2: state updating: the model changed → views show their last lines with a small spinner; the sheet stays usable
S3: state for review: a dimension or frame lost its edge → amber with an exclamation circle; chosen, the hint bar says "The edge this measured is gone", or "The size this showed is gone" for one that came from the model, with the choices "Pick another edge" and "Remove"; a frame says "The face this belongs to is gone" with "Pick another face" and "Remove"
S4: state source missing: the drawn part was deleted → the sheet keeps its last views in grey with "The part was deleted"
S5: state section drawing: after Section → the line across the view follows the pointer with its letter and arrows showing the looking direction, and the hint bar says what to click next; after Detail → a circle with its letter follows it; a click that cannot be used is answered there, for example "Click on a view of the part" or "The line does not cross the part"
S6: state unknown datum: a frame refers to a removed datum → amber, as S3; chosen, the hint bar says "Datum A is gone" with the choices "Pick a face for datum A" and "Remove"
S7: state to check: only an edge like the one that was measured was found → amber with its last value, as S3; chosen, the hint bar asks "The edge this measured has changed · Is this still the one?" with the choices "Pick another edge", "Remove" and "Keep it"
I1: entry: the Drawing tab
I2: click one edge → its length, or its diameter when round; click two edges or points → the distance or the angle; click to place
I3: drag a view → it snaps into line with the view it was projected from; Alt drags it freely; the hint bar says so while a view is chosen
I4: double-click a dimension that came from the model → opens that feature's value in Model
I5: Section: click two points across a view, then click where the section goes; that place decides the looking direction; a point snaps to a corner or to the middle of a round edge and stays with it when the part changes; a line that is almost level or upright becomes so; Esc takes back the last point, then ends the tool; the new view is chosen
I6: Import model dims → places them; Undo takes them all away again; the hint bar says how many were placed and how many have no place, and the properties list those with the reason
I7: hover a row of the hole table → its hole and its tag are highlighted, and the reverse; the hint bar of a chosen table says so
I8: D starts Dimension, and Esc takes back the last pick, then ends it; Delete removes the selected dimension, hole table or view, but not the last view of a sheet; the sections and details taken from a view go with it, and its hole table; Ctrl/Cmd+E opens the PDF options (DLG-EXPORT-03)
I9: Detail: click the middle of what to show larger, click how far around it to show, then click where the detail goes; the properties change its scale
I10: Hole table: a chosen view gets its table at once, otherwise click the view; it is placed where there is room and chosen; "No holes face this view", "This view has a hole table already" and that a section, a detail or an isometric view has none are said in the hint bar, and another view can be clicked; Esc ends the tool
I11: a chosen hole table has the choices "Measure from another point", after which a click on a corner or a round edge of its view becomes 0,0, and then also "Measure from the lower left corner"; when the picked corner is gone, the hint bar says "The corner at 0,0 is gone · The table is measured from where it was"
I12: Add view: opens a menu with "Front", "Back", "Left", "Right", "Top", "Bottom" and "Isometric"; the outline of the chosen view follows the pointer, snaps into line with a view it belongs beside, and a click places it at the sheet's scale and chooses it; Alt places it freely; Esc ends the tool
I13: Note: a click on empty paper starts a text there; a click on an edge first makes an arrow to it, and the next click places the text; type in place, Enter for a new line, a click beside it or Ctrl/Cmd+Enter to finish, Esc to take it back; an empty note is not kept; double-click edits a note, a drag moves it, Delete removes it; a note whose edge is gone is amber as in S3
I14: a sheet's picture is brought up to date shortly after the sheet changed, without holding up the work; until the first one is ready it shows an empty sheet of the right shape
I15: Finish symbol: a click on a face, where a view shows it from the side as a line or a circle, marks it as machined with the finish of the properties; the symbol is on the sheet at once; faces marked in the model have theirs already, and the hint bar says how many marked faces no view of the sheet shows from the side; Esc ends the tool
I16: Tolerance: click a face as in I15, choose what must be right; for one that needs datums, a click on another face takes it as the next datum and gives it the next free letter; OK places the frame and chooses it, a drag moves it, Delete removes the chosen frame, finish symbol or datum; Esc takes back the face, then ends the tool
A1: views, dimensions and table rows can be reached with Tab and are announced, for example "Dimension, 3 1/2 inches, width, top view", and frames and symbols the same way, "Tolerance, Position ⌀0.1 to A, B, top view"
A2: dashed and solid lines differ in pattern and not only in weight
