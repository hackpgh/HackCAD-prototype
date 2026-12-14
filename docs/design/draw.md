# Drawing workspace

## Use cases

### UC-DRAW-01 Draw a part and take it to the bench { #uc-draw-01 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| — | — | — | [DLG-DRAW-01](#dlg-draw-01), [SCR-DRAW-01](#scr-draw-01) | [FL-DRAW-01](#fl-draw-01) |

**Serves.** [F-DRW-1](../definition/features/drw.md#f-drw-1-drawing-sheets-and-projected-views), [F-DRW-2](../definition/features/drw.md#f-drw-2-section-views-and-model-dimensions-on-sheets) · **Satisfies.** F-DRW-1.AC1, F-DRW-1.AC2, F-DRW-1.AC3, F-DRW-1.AC6, F-DRW-2.AC1, F-DRW-2.AC2, F-DRW-2.AC4

**Goal.** Get a true-scale, dimensioned sheet of a part (SRC-15#p9 UC-05).

**Preconditions.**

1. The project has a part with a solid body.

**Trigger.** The member clicks the Drawing tab.

**Main success scenario.**

1. The member clicks New sheet; DLG-DRAW-01 has the sheet, projection and template filled in.
2. The member clicks Create sheet; SCR-DRAW-01 shows the views, the scale and the title block.
3. The member clicks Section and draws a line across the top view.
4. The member clicks Import model dims.
5. The member clicks one more edge to add a missing dimension.
6. The member checks the title block and exports the sheet.

**Alternatives and exceptions.**

- **1a** the project has no solid → the dialog says so and points to Model
- **3a** the line misses the part → "The line does not cross the part", and the line stays active
- **4a** the model has no dimensions → "No model dimensions to import", nothing changes
- **4b** a dimension has no free place → it is listed in the panel as "Not placed", to be dragged onto the sheet

**Postconditions and record.** The sheet is stored in the project and follows the model.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-DRAW-02 Change the model and bring the sheet along { #uc-draw-02 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| — | — | — | [SCR-DRAW-01](#scr-draw-01) | — |

**Serves.** [F-DRW-1](../definition/features/drw.md#f-drw-1-drawing-sheets-and-projected-views) · **Satisfies.** F-DRW-1.AC4, F-DRW-1.AC5

**Goal.** Keep a sheet true after a change.

**Preconditions.**

1. A dimensioned sheet exists.

**Trigger.** The member changes the model and returns to the Drawing tab.

**Main success scenario.**

1. On SCR-DRAW-01 the views and values have changed already.
2. The member looks at anything amber.
3. The member clicks an amber dimension and picks another edge, or removes it.

**Alternatives and exceptions.**

- **2a** nothing is amber → there is nothing to do
- **1a** the model fails to rebuild → the sheet keeps its last good views and says so

**Postconditions and record.** The sheet matches the model, with no silent losses.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-DRAW-03 Finish a shop drawing with holes and tolerances { #uc-draw-03 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| — | — | — | [SCR-DRAW-01](#scr-draw-01) | — |

**Serves.** [F-DRW-3](../definition/features/drw.md#f-drw-3-hole-tables-and-thread-callouts), [F-DRW-4](../definition/features/drw.md#f-drw-4-gdt-basics-and-general-tolerance-block), [F-DRW-2](../definition/features/drw.md#f-drw-2-section-views-and-model-dimensions-on-sheets) · **Satisfies.** F-DRW-2.AC3, F-DRW-3.AC1, F-DRW-3.AC2, F-DRW-3.AC3, F-DRW-4.AC1, F-DRW-4.AC2, F-DRW-4.AC3, F-DRW-4.AC4

**Goal.** Make a drawing a machinist can work from (SRC-15#p9 UC-15).

**Preconditions.**

1. A sheet of a machined part exists, with its holes made by the hole tool.

**Trigger.** The member opens the sheet.

**Main success scenario.**

1. The member selects the top view and clicks Hole table.
2. The member clicks Import model dims; fits and tolerances come along.
3. The member checks the general tolerance in the title block.
4. The member selects a face and clicks Tolerance ▸ Datum, then a bore and Tolerance ▸ Position.
5. The member exports the sheet.

**Alternatives and exceptions.**

- **1a** the view has no holes → "No holes face this view"
- **4a** no datum exists yet → the panel asks for a datum face first

**Postconditions and record.** The sheet has a hole table, callouts, finish symbols and tolerances that follow the model.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

## Flows

### FL-DRAW-01 Make and finish a sheet { #fl-draw-01 }

Use case [UC-DRAW-01](#uc-draw-01) · screens [DLG-DRAW-01](#dlg-draw-01), [SCR-DRAW-01](#scr-draw-01)

**Flow chart.**

```mermaid
flowchart TD
  N1(["New sheet"])
  N2{"Does the part fit the paper?"}
  N3["Pick a larger sheet"]
  N4["Views, scale and title block placed"]
  N5{"Are there hidden depths?"}
  N6["Add a section"]
  N7["Import model dims"]
  N8{"Is anything missing or amber?"}
  N9["Click edges to dimension or repair"]
  N10(["Export the sheet"]):::done
  N1 --> N2
  N2 -- "yes" --> N4
  N2 -- "no" --> N3
  N3 --> N2
  N4 --> N5
  N5 -- "yes" --> N6
  N5 -- "no" --> N7
  N6 --> N7
  N7 --> N8
  N8 -- "yes" --> N9
  N8 -- "no" --> N10
  N9 --> N8
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** The only loop is the last check, which repeats until nothing is missing.

## Screens

### DLG-DRAW-01 New sheet { #dlg-draw-01 }

**Kind:** — · **Use cases:** [UC-DRAW-01](#uc-draw-01) · **Status:** draft

**Purpose.** Asks four questions, all answered beforehand from the project type, so most members press Enter.

**Mockup.** _To draw._

**States.**

- state empty: no solid body in the project → "Nothing to draw yet · Make a part in Model first"; Create sheet is disabled
- state too large: the part does not fit at the smallest scale → "Too big for Letter at 1:100 · Try Tabloid" and the sheet list is highlighted

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| What to draw | parts and assemblies of the project | list with thumbnails; the selection in Model is chosen already |
| Sheet | — | "Letter", "Tabloid", "A4", "A3" and "Landscape" or "Portrait"; set by the project type |
| Projection | — | two pictures, "Third angle (US)" and "First angle (Europe)" |
| Template | drawing templates of the project type | "Plain", "Shop drawing", "Woodworking plan", "Casting" |
| Preview | the sheet as it will be made | views as grey boxes and the scale, "Scale 1:4" |
| Create sheet | — | default button |

</div>

**Entry and exit.**

- entry: Drawing tab ▸ "New sheet"
- Enter creates; Esc closes without a sheet

### SCR-DRAW-01 Drawing workspace { #scr-draw-01 }

**Kind:** — · **Use cases:** [UC-DRAW-01](#uc-draw-01), [UC-DRAW-02](#uc-draw-02), [UC-DRAW-03](#uc-draw-03) · **Status:** draft

**Purpose.** The fourth member of the window's workspaces. It shows paper, so what is on screen is what is printed. The same click-edges rule covers every dimension.

**Mockup.** _To draw._

**States.**

- state no sheets: → "No drawings yet · Click New sheet to draw a part"
- state updating: the model changed → views show their last lines with a small spinner; the sheet stays usable
- state for review: a dimension or frame lost its edge → amber with an exclamation circle and "The edge this measured is gone · Pick another edge or Remove"
- state source missing: the drawn part was deleted → the sheet keeps its last views in grey with "The part was deleted"
- state section drawing: after Section → the line across the view follows the mouse with arrows showing the looking direction
- state unknown datum: a frame refers to a removed datum → amber, as S3

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Sheet | the current sheet | white paper with border, views, dimensions and title block; never drawn in dark mode colours |
| Sheet list | all sheets | thumbnails with names; "New sheet" at the end |
| Title block | document and part properties | name, material, scale, units, general tolerance, drawn by, date, sheet 1 of 2; click a cell to edit it |
| Toolbar | — | "Add view", "Section", "Detail", "Dimension", "Import model dims", "Hole table", "Fit", "Tolerance", "Finish symbol", "Note", "Cut list", "Export" |
| Suggestion line | hint bar | "This part has hidden depths · Add a section" |
| Hole table | holes of the chosen view | columns "Hole", "X", "Y", "Size", "Depth"; can be dragged like a view |
| Properties panel | the selected view, dimension or symbol | scale, hidden lines on or off, label, tolerance |
| Tolerance panel | — | a picture button per characteristic with its name ("Flatness", "Position"), value, datums |

</div>

**Entry and exit.**

- entry: the Drawing tab
- click one edge → its length, or its diameter when round; click two edges or points → the distance or the angle; click to place
- drag a view → it snaps into line with the view it was projected from; Alt drags it freely
- double-click a dimension that came from the model → opens that feature's value in Model
- Section: click two points across a view, then click where the section goes
- Import model dims → places them; Undo takes them all away again
- hover a row of the hole table → its hole is highlighted, and the reverse
- D starts Dimension; Delete removes the selected dimension or view; Ctrl/Cmd+E exports

## UX requirements

### UXR-DRAW-001 Sheets look the same for everyone { #uxr-draw-001 }

A drawing is read by people who have never opened HackCAD, so nothing on it may depend on a member's settings.

| | Statement |
|---|---|
| C1 | A sheet MUST look the same on screen, on paper and in an exported file, in light, dark and high-contrast themes. |
| C2 | A sheet MUST use the Standard dimension style; pills, group letters and parameter names MUST NOT appear on it. |
| V1 | The same sheet captured in the three themes and from its export differs only in anti-aliasing. |
