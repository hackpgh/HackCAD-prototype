# Drawing workspace

## Use cases

### UC-DRAW-01 Draw a part and take it to the bench { #uc-draw-01 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [DLG-DRAW-01](#dlg-draw-01), [SCR-DRAW-01](#scr-draw-01) | [FL-DRAW-01](#fl-draw-01) |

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
- **4b** a dimension has no free place → it is listed in the panel as "Not placed", with the reason why

**Postconditions and record.** The sheet is stored in the project and follows the model.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-DRAW-02 Change the model and bring the sheet along { #uc-draw-02 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-DRAW-01](#scr-draw-01) | [FL-DRAW-02](#fl-draw-02) |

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
- **3a** only an edge like the measured one was found → the hint bar asks whether it is still the one, and Keep it keeps the dimension on that edge (SCR-DRAW-01.S7).

**Postconditions and record.** The sheet matches the model, with no silent losses.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-DRAW-03 Finish a shop drawing with holes and tolerances { #uc-draw-03 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-DRAW-01](#scr-draw-01) | [FL-DRAW-03](#fl-draw-03) |

**Serves.** [F-DRW-3](../definition/features/drw.md#f-drw-3-hole-tables-and-thread-callouts), [F-DRW-4](../definition/features/drw.md#f-drw-4-gdt-basics-and-general-tolerance-block), [F-DRW-2](../definition/features/drw.md#f-drw-2-section-views-and-model-dimensions-on-sheets) · **Satisfies.** F-DRW-2.AC3, F-DRW-3.AC1, F-DRW-3.AC2, F-DRW-3.AC3, F-DRW-4.AC1, F-DRW-4.AC2, F-DRW-4.AC3, F-DRW-4.AC4

**Goal.** Make a drawing a machinist can work from (SRC-15#p9 UC-15).

**Preconditions.**

1. A sheet of a machined part exists, with its holes made by the hole tool.

**Trigger.** The member opens the sheet.

**Main success scenario.**

1. The member selects the top view and clicks Hole table.
2. The member clicks Import model dims; fits and tolerances come along.
3. The member checks the general tolerance in the title block.
4. The member clicks Tolerance, a face and "Use as datum", then the bore and "Position", types the value and clicks OK.
5. The member exports the sheet.

**Alternatives and exceptions.**

- **1a** the view has no holes → "No holes face this view"
- **4a** no datum exists yet → the panel asks to click the faces to measure from, and each one gets a letter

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

### FL-DRAW-02 Change the model and bring the sheet along { #fl-draw-02 }

Use case [UC-DRAW-02](#uc-draw-02) · screens [SCR-DRAW-01](#scr-draw-01)

**Flow chart.**

```mermaid
flowchart TD
  N1(["The member changes the model and returns to the Drawing tab"])
  N2["On SCR-DRAW-01 the views and values have changed already"]
  N3{"the model fails to rebuild?"}
  N4["The member looks at anything amber"]
  N5{"nothing is amber?"}
  N6["The member clicks an amber dimension and picks another edge, or removes it"]
  N7(["The sheet matches the model, with no silent losses"]):::done
  N8(["the sheet keeps its last good views and says so"]):::done
  N9(["there is nothing to do"]):::done
  N1 --> N2
  N2 --> N3
  N3 -- "yes" --> N8
  N3 -- "no" --> N4
  N4 --> N5
  N5 -- "yes" --> N9
  N5 -- "no" --> N6
  N6 --> N7
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** _Timing, concurrency, what happens when the app is closed mid-task._

### FL-DRAW-03 Finish a shop drawing with holes and tolerances { #fl-draw-03 }

Use case [UC-DRAW-03](#uc-draw-03) · screens [SCR-DRAW-01](#scr-draw-01)

**Flow chart.**

```mermaid
flowchart TD
  N1(["The member opens the sheet"])
  N2["The member selects the top view and clicks Hole table"]
  N3{"the view has no holes?"}
  N4["The member clicks Import model dims; fits and tolerances come along"]
  N5["The member checks the general tolerance in the title block"]
  N6["The member clicks Tolerance, a face and Use as datum, then the bore and Position"]
  N7{"no datum exists yet?"}
  N8["The member exports the sheet"]
  N9(["The sheet has a hole table, callouts, finish symbols and tolerances that…"]):::done
  N10(["'No holes face this view'"]):::done
  N11(["the panel asks to click the faces to measure from; each gets a letter"]):::done
  N1 --> N2
  N2 --> N3
  N3 -- "yes" --> N10
  N3 -- "no" --> N4
  N4 --> N5
  N5 --> N6
  N6 --> N7
  N7 -- "yes" --> N11
  N7 -- "no" --> N8
  N8 --> N9
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** _Timing, concurrency, what happens when the app is closed mid-task._

## Screens

### DLG-DRAW-01 New sheet { #dlg-draw-01 }

**Kind:** — · **Use cases:** [UC-DRAW-01](#uc-draw-01) · **Status:** draft

**Purpose.** Asks four questions, all answered beforehand from the project type, so most members press Enter.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/output"
@Screen(title: "New sheet", id: "DLG-DRAW-01", device: .fit, chrome: "windows", window: "dialog")

HStack(alignment: .top, spacing: 20) {
  VStack(alignment: .leading, spacing: 8) {
    HStack(spacing: 8) { Text("What to draw").bold(); Callout(1) }
    ListWidget {
      ListWidgetItem("bookshelf") { Image("DLG-DRAW-01/all.svg").frame(width: 48, height: 32) }
      ListWidgetItem("Side panel L") { Image("DLG-DRAW-01/side.svg").frame(width: 48, height: 32) }
      ListWidgetItem("✓ Shelf") { Image("DLG-DRAW-01/shelf.svg").frame(width: 48, height: 32) }.selected()
      ListWidgetItem("Back panel") { Image("DLG-DRAW-01/back.svg").frame(width: 48, height: 32) }
    }
    .id("E1")
    HStack(spacing: 8) { Text("Sheet").bold(); Callout(2) }
    VStack(alignment: .leading, spacing: 8) {
      ListWidget { ListWidgetItem("✓ Letter").selected(); ListWidgetItem("Tabloid"); ListWidgetItem("A4"); ListWidgetItem("A3") }
      HStack(spacing: 18) { RadioButton("Landscape", checked: true); RadioButton("Portrait") }
    }
    .id("E2")
    HStack(spacing: 8) { Text("Projection").bold(); Callout(3) }
    HStack(spacing: 8) {
      PictureButton(picture: "DLG-DRAW-01/third.svg", name: "Third angle (US)", w: 148, h: 72, width: 162, selected: true)
      PictureButton(picture: "DLG-DRAW-01/first.svg", name: "First angle (Europe)", w: 148, h: 72, width: 162)
    }
    .id("E3")
  }
  .frame(width: 332)
  VStack(alignment: .leading, spacing: 8) {
    HStack(spacing: 8) { Text("Template").bold(); Callout(4) }
    HStack(spacing: 18) { RadioButton("Plain"); RadioButton("Shop drawing"); RadioButton("Woodworking plan", checked: true); RadioButton("Casting") }.id("E4")
    HStack(spacing: 8) { Text("Preview").bold(); Callout(5); Spacer(); Text("Scale 1:4") }.padding(.top, 8)
    Image("DLG-DRAW-01/preview.svg").resizable().frame(width: 440, height: 346).id("E5")
    Spacer()
    HStack(spacing: 8) { Spacer(); PushButton("Create sheet", default: true).state(.focused).id("E6"); Callout(6) }
  }
  .frame(width: 440)
}
.padding(16).frame(width: 824)
```

**States.**

- state empty: no solid body in the project → "Nothing to draw yet · Make a part in Model first"; Create sheet is disabled
- state too large: the part does not fit at the smallest scale → "Too big for Letter at 1:64 · Try Tabloid", a button "Use Tabloid" that chooses it, and the sheet list is highlighted; Create sheet is disabled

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

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/output"
@Screen(title: "cast side plate — HackCAD", id: "SCR-DRAW-01", device: .wide)

struct SheetThumb: View {
  var picture: String
  var name: String
  var selected: Bool = false
  var body: some View {
    VStack(spacing: 4) {
      Image(picture).resizable().frame(width: 159, height: 99)
      if selected { Text("✓ \(name)").bold() } else { Text(name) }
    }
    .padding(6).frame(width: 180).background(.surface).border(selected ? .blue : .separator, width: selected ? 2 : 1).cornerRadius(3)
  }
}
struct Characteristic: View {
  var picture: String
  var name: String
  var selected: Bool = false
  var body: some View {
    HStack(spacing: 2) { Image(picture).resizable().frame(width: 23, height: 16); if selected { Text(name).font(.caption).bold() } else { Text(name).font(.caption) }; Spacer() }
      .padding(3).frame(width: 127).background(.surface).border(selected ? .blue : .separator, width: selected ? 2 : 1).cornerRadius(3)
  }
}

AppWindow(tab: "Drawing", type: "Machining", units: "mm · 0.01", selected: "Ø22 H7 selected",
  hint: HStack(spacing: 8) { HStack(spacing: 5) { Text("This part has hidden depths"); PushButton("Add a section"); PushButton("Not on this sheet") }.id("E5"); Callout(5) }) tools: {
  HBoxLayout(spacing: 4) {
    ToolButton("Add view"); ToolButton("Section"); ToolButton("Detail"); ToolButton("Dimension"); ToolButton("Import model dims"); ToolButton("Hole table")
    ToolButton("Finish symbol"); ToolButton("Tolerance", checked: true); ToolButton("Note"); ToolButton("Cut list"); ToolButton("Plan set"); ToolButton("Export PDF")
  }
  .id("E4")
  Callout(4)
} left: {
  HBoxLayout { Callout(2); Label("Sheets") }
  VStack(spacing: 10) {
    SheetThumb(picture: "SCR-DRAW-01/sheet1.svg", name: "Side plate", selected: true)
    SheetThumb(picture: "SCR-DRAW-01/sheet2.svg", name: "Gantry")
    PushButton("New sheet").frame(width: 180)
    Spacer()
  }
  .padding(10).frame(maxWidth: .infinity, maxHeight: .infinity).background(.surface).border(.separator).id("E2")
} viewport: {
  ZStack(alignment: .topLeading) {
    Image("SCR-DRAW-01/viewport.svg").resizable().frame(width: 904, height: 682)
    Region(w: 864, h: 611).id("E1").padding(.leading, 20).padding(.top, 36)
    Region(w: 392, h: 93).id("E3").padding(.leading, 480).padding(.top, 542)
    Region(w: 326, h: 160).id("E6").padding(.leading, 520).padding(.top, 296)
  }
  .frame(maxWidth: .infinity, maxHeight: .infinity)
} right: {
  HBoxLayout { Callout(7); Label("Properties") }
  VBoxLayout(spacing: 8) {
    Head(title: "Front view · Ø22 H7")
    FormLayout {
      FormRow("Scale:") { ComboBox(items: ["1:1", "1:2", "1:4"], currentText: "1:2") }
      FormRow("Hidden lines:") { CheckBox("On", checked: true) }
      FormRow("Tangent edges:") { CheckBox("On") }
      FormRow("Reference bodies:") { CheckBox("On") }
      FormRow("Label:") { LineEdit("Ø22 H7") }
    }
    PushButton("Tolerance in the model…")
  }
  .padding(6).id("E7")
  Separator()
  HBoxLayout { Callout(8); Label("Tolerance") }
  VBoxLayout(spacing: 8) {
    HStack { Text("Bore 2").bold(); Spacer(); PushButton("Use as datum") }
    LazyVGrid(columns: [GridItem(.flexible()), GridItem(.flexible())], spacing: 5) {
      Characteristic(picture: "SCR-DRAW-01/flatness.svg", name: "Flatness")
      Characteristic(picture: "SCR-DRAW-01/circularity.svg", name: "Circularity")
      Characteristic(picture: "SCR-DRAW-01/perpendicularity.svg", name: "Perpendicularity")
      Characteristic(picture: "SCR-DRAW-01/parallelism.svg", name: "Parallelism")
      Characteristic(picture: "SCR-DRAW-01/position.svg", name: "Position", selected: true)
      Characteristic(picture: "SCR-DRAW-01/runout.svg", name: "Runout")
    }
    Text("The axis of the hole or pin lies in a round zone of this diameter around its exact place.").font(.caption)
    FormLayout {
      FormRow("Value:") { LineEdit("0.1 mm").state(.focused) }
      FormRow("Datums:") { ComboBox(items: ["A", "B"], currentText: "A"); ComboBox(items: ["A", "B"], currentText: "B"); ComboBox(items: ["–", "A", "B"], currentText: "–") }
    }
    Spacer()
    HBoxLayout(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("OK", default: true) }
  }
  .padding(6).frame(maxHeight: .infinity).id("E8")
} history: {
  Step(label: "Plate"); Step(label: "Ribs"); Step(label: "Fillets"); Step(label: "Machined"); Step(label: "Fit")
  RollbackBar()
}
```

**States.**

- state no sheets: → "No drawings yet · Click New sheet to draw a part"
- state updating: the model changed → views show their last lines with a small spinner; the sheet stays usable
- state for review: a dimension or frame lost its edge → amber with an exclamation circle; chosen, the hint bar says "The edge this measured is gone", or "The size this showed is gone" for one that came from the model, with the choices "Pick another edge" and "Remove"; a frame says "The face this belongs to is gone" with "Pick another face" and "Remove"
- state source missing: the drawn part was deleted → the sheet keeps its last views in grey with "The part was deleted"
- state section drawing: after Section → the line across the view follows the pointer with its letter and arrows showing the looking direction, and the hint bar says what to click next; after Detail → a circle with its letter follows it; a click that cannot be used is answered there, for example "Click on a view of the part" or "The line does not cross the part"
- state unknown datum: a frame refers to a removed datum → amber, as S3; chosen, the hint bar says "Datum A is gone" with the choices "Pick a face for datum A" and "Remove"
- state to check: only an edge like the one that was measured was found → amber with its last value, as S3; chosen, the hint bar asks "The edge this measured has changed · Is this still the one?" with the choices "Pick another edge", "Remove" and "Keep it"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Sheet | the current sheet | white paper with border, views, dimensions and title block; never drawn in dark mode colours |
| Sheet list | all sheets | a column on the left of the sheet: thumbnails with names and the paper size; "New sheet" at the end; a sheet's menu has "Delete sheet" |
| Title block | document and part properties | name, material, scale, units, general tolerance, drawn by, date, sheet 1 of 2; click a cell to edit it |
| Toolbar | — | "Add view", "Section", "Detail", "Dimension", "Import model dims", "Hole table", "Finish symbol", "Tolerance", "Note", "Cut list", "Export PDF"; "Plan set" (DLG-WOOD-03) in a project whose type or tool set has the plans, as Woodworking; and "Turning template" (DLG-WOOD-02) while the project has a turned part |
| Suggestion line | hint bar | "This part has hidden depths" with the buttons "Add a section", which starts Section with a line through the largest of them, and "Not on this sheet", after which the sheet does not say it again |
| Hole table | holes of the chosen view | columns "Hole", "X", "Y", "Size", "Depth", with the tag of each row beside its hole and "0,0" at the point they are measured from; can be dragged like a view; a hole keeps its tag while its size stays, and a tag is never given twice; one that is higher than the sheet goes on beside itself; when the part loses its last hole it says "No holes face this view" |
| Properties panel | the selected view, dimension, hole table or symbol | scale from the scales of the document's units, hidden lines, tangent edges and reference bodies on or off, label; the tolerance of a dimension as in SCR-MACH-02, or for one from the model "Tolerance in the model…"; for a finish symbol, and while its tool is on, the finish as in SCR-MACH-04 |
| Tolerance panel | the picked face or the chosen frame | the name of the face with "Use as datum", or "This is datum A"; a picture button per characteristic with its name ("Flatness", "Position"), and one that does not suit the face says why; a sentence that says what the chosen one asks for; value; "Datums" with a list each for "First datum", "Second datum" and "Third datum", as many as the characteristic takes |

</div>

**Entry and exit.**

- entry: the Drawing tab
- click one edge → its length, or its diameter when round; click two edges or points → the distance or the angle; click to place
- drag a view → it snaps into line with the view it was projected from; Alt drags it freely; the hint bar says so while a view is chosen
- double-click a dimension that came from the model → opens that feature's value in Model
- Section: click two points across a view, then click where the section goes; that place decides the looking direction; a point snaps to a corner or to the middle of a round edge and stays with it when the part changes; a line that is almost level or upright becomes so; Esc takes back the last point, then ends the tool; the new view is chosen
- Import model dims → places them; Undo takes them all away again; the hint bar says how many were placed and how many have no place, and the properties list those with the reason
- hover a row of the hole table → its hole and its tag are highlighted, and the reverse; the hint bar of a chosen table says so
- D starts Dimension, and Esc takes back the last pick, then ends it; Delete removes the selected dimension, hole table or view, but not the last view of a sheet; the sections and details taken from a view go with it, and its hole table; Ctrl/Cmd+E opens the PDF options (DLG-EXPORT-03)
- Detail: click the middle of what to show larger, click how far around it to show, then click where the detail goes; the properties change its scale
- Hole table: a chosen view gets its table at once, otherwise click the view; it is placed where there is room and chosen; "No holes face this view", "This view has a hole table already" and that a section, a detail or an isometric view has none are said in the hint bar, and another view can be clicked; Esc ends the tool
- a chosen hole table has the choices "Measure from another point", after which a click on a corner or a round edge of its view becomes 0,0, and then also "Measure from the lower left corner"; when the picked corner is gone, the hint bar says "The corner at 0,0 is gone · The table is measured from where it was"
- Add view: opens a menu with "Front", "Back", "Left", "Right", "Top", "Bottom" and "Isometric"; the outline of the chosen view follows the pointer, snaps into line with a view it belongs beside, and a click places it at the sheet's scale and chooses it; Alt places it freely; Esc ends the tool
- Note: a click on empty paper starts a text there; a click on an edge first makes an arrow to it, and the next click places the text; type in place, Enter for a new line, a click beside it or Ctrl/Cmd+Enter to finish, Esc to take it back; an empty note is not kept; double-click edits a note, a drag moves it, Delete removes it; a note whose edge is gone is amber as in S3
- a sheet's picture is brought up to date shortly after the sheet changed, without holding up the work; until the first one is ready it shows an empty sheet of the right shape
- Finish symbol: a click on a face, where a view shows it from the side as a line or a circle, marks it as machined with the finish of the properties; the symbol is on the sheet at once; faces marked in the model have theirs already, and the hint bar says how many marked faces no view of the sheet shows from the side; Esc ends the tool
- Tolerance: click a face as in I15, choose what must be right; for one that needs datums, a click on another face takes it as the next datum and gives it the next free letter; OK places the frame and chooses it, a drag moves it, Delete removes the chosen frame, finish symbol or datum; Esc takes back the face, then ends the tool

## UX requirements

### UXR-DRAW-001 Sheets look the same for everyone { #uxr-draw-001 }

A drawing is read by people who have never opened HackCAD, so nothing on it may depend on a member's settings.

| | Statement |
|---|---|
| C1 | A sheet MUST look the same on screen, on paper and in an exported file, in light, dark and high-contrast themes. |
| C2 | A sheet MUST use the Standard dimension style; pills, group letters and parameter names MUST NOT appear on it. |
| V1 | The same sheet captured in the three themes and from its export differs only in anti-aliasing. |
