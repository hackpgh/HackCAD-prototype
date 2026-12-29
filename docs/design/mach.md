# Machining annotations, casting

## Use cases

### UC-MACH-01 A plate with toleranced holes { #uc-mach-01 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-MACH-01](#scr-mach-01), [SCR-MACH-02](#scr-mach-02), [SCR-MACH-03](#scr-mach-03), [SCR-MACH-04](#scr-mach-04) | [FL-MACH-02](#fl-mach-02) |

**Serves.** [F-MACH-1](../definition/features/mach.md#f-mach-1-metal-stock-library), [F-MACH-2](../definition/features/mach.md#f-mach-2-tolerances-and-iso-286-fits), [F-MACH-3](../definition/features/mach.md#f-mach-3-hole-wizard-with-thread-standards), [F-MACH-4](../definition/features/mach.md#f-mach-4-mark-as-machined) · **Satisfies.** F-MACH-1.AC1, F-MACH-1.AC2, F-MACH-1.AC3, F-MACH-2.AC1, F-MACH-2.AC2, F-MACH-2.AC3, F-MACH-2.AC4, F-MACH-3.AC1, F-MACH-3.AC2, F-MACH-3.AC3, F-MACH-3.AC4, F-MACH-4.AC1, F-MACH-4.AC2, F-MACH-4.AC3

**Goal.** Give a plate everything the shop must know (SRC-15#p9 UC-15).

**Preconditions.**

1. A Machining project is open.

**Trigger.** The member opens the Metal stock shelf.

**Main success scenario.**

1. On SCR-MACH-01 the member drags in a plate and types its length.
2. The member presses H; on SCR-MACH-03 picks Tapped, M5 × 0.8 and clicks four points.
3. The member selects a bore; on SCR-MACH-02 picks Press or H7 and reads the limits.
4. On SCR-MACH-04 the member marks the faces that will be machined.
5. The member makes the shop drawing.

**Alternatives and exceptions.**

- **2a** the drill would come out of the other side → the panel offers a through hole
- **3a** the bore is larger than 120 mm → the member types limits instead

**Postconditions and record.** A part with stock, threads, limits and machined faces, all of which the drawing shows.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-MACH-02 From finished part to pattern { #uc-mach-02 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-MACH-05](#scr-mach-05) | [FL-MACH-01](#fl-mach-01) |

**Serves.** [F-MACH-5](../definition/features/mach.md#f-mach-5-casting-patterns) · **Satisfies.** F-MACH-5.AC1, F-MACH-5.AC2, F-MACH-5.AC3, F-MACH-5.AC4, F-MACH-5.AC5, F-MACH-5.AC6, F-MACH-5.AC7, F-MACH-5.AC8

**Goal.** Make a pattern that can be printed, pressed in sand and cast.

**Preconditions.**

1. The part is finished, its machined faces are marked and the Casting tool set is on.

**Trigger.** The member selects the part ▸ Casting ▸ Make pattern.

**Main success scenario.**

1. On SCR-MACH-05 the member sets metal and mould and clicks the parting face.
2. The member runs Draft check and adds 2° to the red faces.
3. The member sets the machining allowance and leaves small holes solid.
4. The member accepts the shrink value and runs Core check.
5. The member sends the pattern to the Print tab.

**Alternatives and exceptions.**

- **1a** the face is not flat → another face is asked for
- **2a** a face cannot take the draft → it stays red, with the reason
- **4a** the metal has no sourced value → the member types the space's own
- T1 — the member drags a face of the pattern later → the edit is refused with a way to the finished part

**Postconditions and record.** A pattern marked print, an as-cast shape for the CNC job, and the finished part as it was.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

## Flows

### FL-MACH-01 Pattern steps { #fl-mach-01 }

Use case [UC-MACH-02](#uc-mach-02) · screens [SCR-MACH-05](#scr-mach-05)

**Flow chart.**

```mermaid
flowchart TD
  N1(["Make pattern"])
  N2["Metal, mould and parting face"]
  N3{"Red faces in Draft check?"}
  N4["Add draft, or change the part"]
  N5["Machining allowance"]
  N6["Shrink"]
  N7{"Holes across the pull?"}
  N8{"Drill later or use a core?"}
  N9(["Print the pattern"]):::done
  N1 --> N2
  N2 --> N3
  N3 -- "yes" --> N4
  N3 -- "no" --> N5
  N4 --> N3
  N5 --> N6
  N6 --> N7
  N7 -- "yes" --> N8
  N7 -- "no" --> N9
  N8 -- "chosen" --> N9
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** Each step can be repeated; the pattern is worked out again from the finished part every time.

### FL-MACH-02 A plate with toleranced holes { #fl-mach-02 }

Use case [UC-MACH-01](#uc-mach-01) · screens [SCR-MACH-01](#scr-mach-01), [SCR-MACH-02](#scr-mach-02), [SCR-MACH-03](#scr-mach-03), [SCR-MACH-04](#scr-mach-04)

**Flow chart.**

```mermaid
flowchart TD
  N1(["The member opens the Metal stock shelf"])
  N2["On SCR-MACH-01 the member drags in a plate and types its length"]
  N3["The member presses H; on SCR-MACH-03 picks Tapped, M5 × 0.8 and clicks four…"]
  N4{"the drill would come out of the other side?"}
  N5["The member selects a bore; on SCR-MACH-02 picks Press or H7 and reads the…"]
  N6{"the bore is larger than 120 mm?"}
  N7["On SCR-MACH-04 the member marks the faces that will be machined"]
  N8["The member makes the shop drawing"]
  N9(["A part with stock, threads, limits and machined faces, all of which the…"]):::done
  N10(["the panel offers a through hole"]):::done
  N11(["the member types limits instead"]):::done
  N1 --> N2
  N2 --> N3
  N3 --> N4
  N4 -- "yes" --> N10
  N4 -- "no" --> N5
  N5 --> N6
  N6 -- "yes" --> N11
  N6 -- "no" --> N7
  N7 --> N8
  N8 --> N9
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** _Timing, concurrency, what happens when the app is closed mid-task._

## Screens

### SCR-MACH-01 Metal stock shelf { #scr-mach-01 }

**Kind:** — · **Use cases:** [UC-MACH-01](#uc-mach-01) · **Status:** draft

**Purpose.**

Works like the lumber shelf, so members learn it once.

The shelf picks what the metal is, and the properties ask how long it is: the length stands beside OK, where every other tool has its sizes. The tool Metal bar in the toolbar takes the metal that the next part gets, or opens the shelf when there is none. The first length that is offered, 6 in or 150 mm, and the width of a plate, 4 in or 100 mm, are only a start. A round or square tube shares the button Tube; its sizes say which.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/output"
@Screen(title: "camera bracket — HackCAD", id: "SCR-MACH-01", device: .wide)

AppWindow(type: "Machining", selected: "Flat bar 1/4 × 2 in", units: "in · 1/32", hint: "Type the length, then press Enter") tools: {
  ToolButton("Metal bar"); ToolButton("Parameters"); ToolButton("Sketch"); ToolButton("Extrude"); ToolButton("Fillet"); ToolButton("Hole"); ToolButton("Fit"); ToolButton("Mark as machined"); ToolButton("Insert part"); ToolButton("Pattern")
} left: {
  Label("Model tree")
  TreeWidget { TreeWidgetItem("Flat bar 1/4 × 2 in") { ProcessChip(process: "CNC", on: true) }.selected() }.frame(height: 60)
  Label("Library")
  VStack(alignment: .leading, spacing: 7) {
    HStack(spacing: 8) { Text("Metal stock").bold(); Callout(1) }
    LineEdit(placeholderText: "Search sizes").frame(width: 232)
    LazyVGrid(columns: [GridItem(.flexible()), GridItem(.flexible()), GridItem(.flexible())], spacing: 5) {
      PictureButton(picture: "SCR-MACH-01/flat.svg", name: "Flat bar", w: 62, h: 34, width: 74, selected: true)
      PictureButton(picture: "SCR-MACH-01/plate.svg", name: "Plate", w: 62, h: 34, width: 74)
      PictureButton(picture: "SCR-MACH-01/round.svg", name: "Round", w: 62, h: 34, width: 74)
      PictureButton(picture: "SCR-MACH-01/square.svg", name: "Square", w: 62, h: 34, width: 74)
      PictureButton(picture: "SCR-MACH-01/tube.svg", name: "Tube", w: 62, h: 34, width: 74)
      PictureButton(picture: "SCR-MACH-01/angle.svg", name: "Angle", w: 62, h: 34, width: 74)
    }
    .frame(width: 232).id("E1")
    HStack(spacing: 8) { Text("Size").bold(); Callout(2) }
    ListWidget {
      Text("Inch").bold().padding(.horizontal, 6)
      ListWidgetItem("1/8 × 1 in"); ListWidgetItem("3/16 × 1 1/2 in"); ListWidgetItem("1/4 × 2 in ✓").selected(); ListWidgetItem("3/8 × 3 in")
      Text("Metric").bold().padding(.horizontal, 6)
      ListWidgetItem("3 × 25 mm"); ListWidgetItem("6 × 50 mm"); ListWidgetItem("10 × 80 mm")
    }
    .frame(width: 232).id("E2")
    HStack(spacing: 8) { Text("Alloy").bold(); Callout(3) }
    ComboBox(items: ["Aluminium 6061-T6", "Steel 1018", "Stainless 304", "Brass 360"], currentText: "Aluminium 6061-T6").frame(width: 232).id("E3")
    Spacer()
    PushButton("Use this stock").frame(width: 232)
  }
  .padding(8).frame(width: 250, maxHeight: .infinity).border(.separator)
} viewport: {
  Viewport(picture: "SCR-MACH-01/viewport.svg", cube: "shared/cube-iso.svg")
} right: {
  Label("Properties")
  VBoxLayout(spacing: 10) {
    Head(title: "Flat bar 1/4 × 2 in")
    Label("Aluminium 6061-T6")
    HStack(spacing: 8) { Text("Length").bold(); Callout(4) }
    LineEdit("plate_l + 1/2 in").state(.focused).frame(width: 200).id("E4")
    Spacer()
    HBoxLayout(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("OK", default: true) }
  }
  .padding(6).frame(maxHeight: .infinity)
} history: {
  Step(label: "Stock: flat bar · preview", state: "active")
  RollbackBar()
}
```

**States.**

- state no match: the search finds nothing → "No such size · Add your own"
- state error: the length is 0 or empty → red field, "Enter a length"; for a plate also "Enter a width"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Shape buttons | — | "Flat bar", "Plate", "Round", "Square", "Tube", "Angle" with pictures |
| Size list | the shape's sizes | inch and metric groups, each in one block; the units of the project first; a ✓ after the one in use |
| Alloy | what the source of the size sells | such as "Aluminium 6061-T6", "Steel 1018", "Stainless 304", "Brass 360"; every known alloy for a size of the space or of one's own |
| Length | — | in the properties of the tool Metal bar: a field that takes a formula; under it Width, for a plate only |

</div>

**Entry and exit.**

- drag a size into the view, or double-click it → the tool Metal bar with a bar at the origin, beside what is there when there is something, its length ready to type
- "Use this stock" → sets it for the selected part, as for wood; with nothing selected → the same as I1

### SCR-MACH-02 Tolerance and fit { #scr-mach-02 }

**Kind:** — · **Use cases:** [UC-MACH-01](#uc-mach-01) · **Status:** draft

**Purpose.**

Purpose first, code beside it, numbers always visible: what the chosen pair comes to stands above the long list of fits, not below it.
The list goes from loose to fixed and says in plain words what each fit does; the codes are there for those who know them.

The tool is called "Tolerance", as a fit is one of the ways to give one. It works on every typed size of a part; the lists of parts and
sizes reach the ones that no face stands for. A dimension that only a sheet has gets the same panel in the properties of the sheet
(SCR-DRAW-01.E7).

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/output"
@Screen(title: "cast side plate — HackCAD", id: "SCR-MACH-02", device: .wide)

struct FitRow: View {
  var name: String
  var use: String
  var selected: Bool = false
  var body: some View {
    VStack(alignment: .leading, spacing: 1) { Text(selected ? "✓ \(name)" : name).bold(); Text(use).font(.caption) }
      .padding(.horizontal, 7).padding(.vertical, 4).frame(width: 226, alignment: .leading).background(selected ? .blue.opacity(0.18) : .surface).border(selected ? .blue : .separator, width: selected ? 2 : 1)
  }
}

AppWindow(type: "Machining", units: "mm · 0.01", selected: "Bore Ø22 selected", hint: "Choose how the shaft should fit, then press Enter") tools: {
  ToolButton("Parameters"); ToolButton("Sketch"); ToolButton("Extrude"); ToolButton("Fillet")
  ToolButton("Hole"); ToolButton("Tolerance", checked: true); ToolButton("Mark as machined"); ToolButton("Insert part"); ToolButton("Pattern")
} left: {
  Label("Model tree")
  TabWidget(selection: "Parts") {
    Tab("Parts") { TreeWidget { TreeWidgetItem("Y rails × 2") { ProcessChip(process: "bought") }; TreeWidgetItem("X beam") { ProcessChip(process: "bought") }; TreeWidgetItem("Side plate") { ProcessChip(process: "cast", on: true) }.selected() } }
    Tab("Sketches") { Label("") }
  }
  .frame(maxHeight: .infinity)
  Label("Library")
  ListWidget { ListWidgetItem("Metal stock"); ListWidgetItem("Hardware"); ListWidgetItem("Bearings") }
} viewport: {
  Viewport(picture: "SCR-MACH-02/viewport.svg", cube: "shared/cube-iso.svg")
} right: {
  Label("Properties")
  VBoxLayout(spacing: 6) {
    HStack(spacing: 8) { Head(title: "Tolerance"); Callout(1) }
    FormLayout {
      FormRow("Part:") { ComboBox(items: ["Side plate", "X beam"], currentText: "Side plate") }
      FormRow("Size:") { ComboBox(items: ["Bore · diameter · Ø22 H7"], currentText: "Bore · diameter · Ø22 H7") }
    }
    VStack(alignment: .leading, spacing: 4) {
      Choice(items: ["None", "±", "Plus and minus"], now: "Fit")
      Choice(items: ["Limits", "Fit"], now: "Fit")
    }
    .id("E1")
    HStack(spacing: 6) { VStack(alignment: .leading, spacing: 2) { Text("Hole 22.000 to 22.021 mm"); Text("Shaft 21.980 to 21.993 mm"); Text("Gap 0.007 to 0.041 mm") }.id("E5"); Callout(5) }
    HStack(spacing: 6) {
      VStack(spacing: 0) {
        FitRow(name: "Running · H8/f7", use: "Turns and stays centred")
        FitRow(name: "Sliding · H7/g6", use: "Slides by hand with almost no play", selected: true)
        FitRow(name: "Locating · H7/h6", use: "Goes together by hand and comes apart again")
        FitRow(name: "Press · H7/p6", use: "Pushed in with a press and stays put")
      }
      .id("E3")
      Callout(3)
    }
    HStack(spacing: 6) { HStack(spacing: 6) { Label("Hole"); ComboBox(items: ["H7", "H8", "H9", "H11"], currentText: "H7").frame(width: 62); Label("Shaft"); ComboBox(items: ["g6", "h6", "p6"], currentText: "g6").frame(width: 62) }.id("E4"); Callout(4) }
    HStack(spacing: 6) { Image("SCR-MACH-02/gap.svg").resizable().frame(width: 200, height: 107).id("E6"); Callout(6) }
    Separator()
    HStack(spacing: 6) { Text("After ±, Plus and minus or Limits, in place of the fits:").font(.caption); Callout(2) }
    VStack(alignment: .leading, spacing: 4) {
      HStack(spacing: 6) { Label("Upper"); LineEdit("0.021").frame(width: 70); Label("Lower"); LineEdit("0").frame(width: 70) }
      Text("22.000 to 22.021")
    }
    .id("E2")
    Spacer()
    HBoxLayout(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("OK", default: true) }
  }
  .padding(6).frame(maxHeight: .infinity)
} history: {
  Step(label: "Plate"); Step(label: "Ribs"); Step(label: "Fillets"); Step(label: "Machined"); Step(label: "Bore", state: "active")
  RollbackBar()
}
```

**States.**

- state out of range: the size is outside the tables → "Fits cover sizes above 0 and up to 120 mm" and the typed types remain
- state error: the upper limit is below the lower → red, "The larger size goes on top"
- state not round: the dimension is not a diameter → "Fit" is grey, "Fits are for holes and shafts"
- state own values: typed values stand in place of those of a fit → "Your own values: H7 is +0.021 / 0.000" and "Back to H7"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Tolerance type | the size that is chosen, by its face, its label in the view, or the lists of parts and sizes above | "None", "±", "Plus and minus", "Limits", "Fit" |
| Value fields | — | one or two numbers or formulas: "±", or "Upper" and "Lower", or "Largest" and "Smallest"; the line "21.95 to 22.05" |
| Fit list | size and type of the geometry | rows by purpose, from loose to fixed: "Sliding · H7/g6", "Locating · H7/h6", "Press · H7/p6"; each with a one-line use |
| Code fields | — | "Hole" and "Shaft", each a list of the codes in the table, for those who know; below the fit list |
| Result | — | "Hole 22.000 to 22.021 mm", "Shaft 21.980 to 21.993 mm" and "Gap 0.007 to 0.041 mm"; an overlap is named as such; above the fit list, so that it is in sight while a row is chosen; on hover the standard and its edition |
| Gap picture | a pair | hole and shaft in section, the gap magnified |

</div>

**Entry and exit.**

- entry: the tool "Tolerance", with the bore that is selected; or "Tolerance…" in the menu of a dimension in a sketch; or "Tolerance in the model…" beside a dimension of a sheet that comes from the model
- choose a row → the label on the model changes at once, such as "Ø22 H7"
- Enter commits and the tool stays for the next size; Esc restores the former tolerance, and once more ends the tool

### SCR-MACH-03 Hole wizard: threads and screws { #scr-mach-03 }

**Kind:** — · **Use cases:** [UC-MACH-01](#uc-mach-01) · **Status:** draft

**Purpose.** Adds the wall charts to the hole tool; placing and patterning holes stay as they are for every project type, and so do the sizes, the slot and the inserts of SCR-MODEL-08, which is the same panel.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/output"
@Screen(title: "cast side plate — HackCAD", id: "SCR-MACH-03", device: .wide)

AppWindow(type: "Machining", units: "mm · 0.01", selected: "2 points picked", hint: "Click points on the face, one for each hole") tools: {
  ToolButton("Parameters"); ToolButton("Sketch"); ToolButton("Extrude"); ToolButton("Fillet")
  ToolButton("Hole", checked: true); ToolButton("Fit"); ToolButton("Mark as machined"); ToolButton("Insert part"); ToolButton("Pattern")
} left: {
  Label("Model tree")
  TabWidget(selection: "Parts") {
    Tab("Parts") { TreeWidget { TreeWidgetItem("Y rails × 2") { ProcessChip(process: "bought") }; TreeWidgetItem("X beam") { ProcessChip(process: "bought") }; TreeWidgetItem("Side plate") { ProcessChip(process: "cast", on: true) }.selected() } }
    Tab("Sketches") { Label("") }
  }
  .frame(maxHeight: .infinity)
  Label("Library")
  ListWidget { ListWidgetItem("Metal stock"); ListWidgetItem("Hardware"); ListWidgetItem("Bearings") }
} viewport: {
  Viewport(picture: "SCR-MACH-03/viewport.svg", cube: "shared/cube-iso.svg")
} right: {
  Label("Properties")
  VBoxLayout(spacing: 10) {
    HStack(spacing: 8) { Head(title: "Hole"); Callout(1) }
    LazyVGrid(columns: [GridItem(.flexible()), GridItem(.flexible())], spacing: 6) {
      PictureButton(picture: "SCR-MACH-03/clearance.svg", name: "Simple", w: 110, h: 62, width: 124)
      PictureButton(picture: "SCR-MACH-03/tapped.svg", name: "Tapped", w: 110, h: 62, width: 124)
      PictureButton(picture: "SCR-MACH-03/counterbored.svg", name: "Counterbore", w: 110, h: 62, width: 124, selected: true)
      PictureButton(picture: "SCR-MACH-03/countersunk.svg", name: "Countersink", w: 110, h: 62, width: 124)
    }
    .id("E1")
    FormLayout {
      FormRow("Standard:") { ComboBox(items: ["Metric", "UNC", "UNF"], currentText: "Metric").frame(width: 130).id("E2"); Callout(2) }
      FormRow("Size:") { ComboBox(items: ["M4 × 0.7", "M5 × 0.8", "M6 × 1"], currentText: "M5 × 0.8").frame(width: 130).id("E3"); Callout(3) }
      FormRow("Depth:") { ComboBox(items: ["Through"], currentText: "Through", editable: true).frame(width: 130).id("E4"); Callout(4) }
    }
    HStack(spacing: 8) { Head(title: "Closeness"); Callout(6) }
    VStack(alignment: .leading, spacing: 5) { RadioButton("Close · Ø5.3 mm"); RadioButton("Normal · Ø5.5 mm", checked: true); RadioButton("Loose · Ø5.8 mm") }.id("E6")
    HStack(spacing: 8) { Head(title: "Result"); Callout(5) }
    Text("Hole 5.5 mm, head 10 mm, 5 mm deep").id("E5")
    Spacer()
    HBoxLayout(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("OK", default: true) }
  }
  .padding(6).frame(maxHeight: .infinity)
} history: {
  Step(label: "Plate"); Step(label: "Ribs"); Step(label: "Fillets"); Step(label: "Hole · preview", state: "active")
  RollbackBar()
}
```

**States.**

- state too deep: the drill with its point would leave the part, or less than 1 mm of it → amber, "The drill comes out the other side." or "The drill leaves less than 1 mm below it.", with the button "Make it a through hole"; OK still works
- state own size: a value was typed over → "own size · standard 10 mm" below the sizes, with "Back to standard"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Type | — | "Simple" (a clearance hole), "Tapped", "Counterbore", "Countersink" as pictures in section, among the types of SCR-MODEL-08 |
| Standard | — | "Metric", "UNC", "UNF"; the project's units choose the first; hidden for an insert |
| Size | thread table | "M5 × 0.8", "#10-24", "1/4-20", and Custom for a hole without a screw |
| Depth | — | "Through" or a depth; for a tapped hole the depth of the thread |
| Result | — | "Tap drill 4.2 mm, 12.4 mm deep" or "Hole 5.5 mm, head 10 mm, 5 mm deep"; the share of thread and the standard it is from show on hover |
| Closeness | clearance holes | "Close · Ø5.3 mm", "Normal · Ø5.5 mm", "Loose · Ø5.8 mm"; in inches with the drill's name, "Normal · #2 (0.221 in)" |

</div>

**Entry and exit.**

- entry: H, "Hole", or "Hole wizard" of a machining project, which opens the same panel with Tapped chosen
- click points on the face → a hole at each

### SCR-MACH-04 Mark as machined { #scr-mach-04 }

**Kind:** — · **Use cases:** [UC-MACH-01](#uc-mach-01) · **Status:** draft

**Purpose.** One mark that three later tools read.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/output"
@Screen(title: "cast side plate — HackCAD", id: "SCR-MACH-04", device: .wide)

struct FaceRow: View {
  var name: String
  var body: some View { HStack { Text(name); Spacer(); Text("√ Ra 3.2").foregroundStyle(.green) }.padding(.horizontal, 7).padding(.vertical, 4) }
}

AppWindow(type: "Machining", units: "mm · 0.01", selected: "6 faces selected", hint: "Click a marked face again to remove its mark") tools: {
  ToolButton("Parameters"); ToolButton("Sketch"); ToolButton("Extrude"); ToolButton("Fillet")
  ToolButton("Hole"); ToolButton("Fit"); ToolButton("Mark as machined", checked: true); ToolButton("Insert part"); ToolButton("Pattern")
} left: {
  Label("Model tree")
  TabWidget(selection: "Parts") {
    Tab("Parts") { TreeWidget { TreeWidgetItem("Y rails × 2") { ProcessChip(process: "bought") }; TreeWidgetItem("X beam") { ProcessChip(process: "bought") }; TreeWidgetItem("Side plate") { ProcessChip(process: "cast", on: true) }.selected() } }
    Tab("Sketches") { Label("") }
  }
  .frame(maxHeight: .infinity)
  Label("Library")
  ListWidget { ListWidgetItem("Metal stock"); ListWidgetItem("Hardware"); ListWidgetItem("Bearings") }
} viewport: {
  ZStack(alignment: .topLeading) {
    Viewport(picture: "SCR-MACH-04/viewport.svg", cube: "shared/cube-iso.svg")
    Region(w: 620, h: 600).id("E3").padding(.leading, 160).padding(.top, 50)
  }
} right: {
  Label("Properties")
  VBoxLayout(spacing: 10) {
    Head(title: "Mark as machined")
    HStack(spacing: 8) { Head(title: "Finish"); Callout(1) }
    VStack(alignment: .leading, spacing: 8) {
      RadioButton("Ra 0.8  ·  smooth as ground")
      RadioButton("Ra 1.6")
      RadioButton("Ra 3.2", checked: true)
      RadioButton("Ra 6.3  ·  visible tool marks")
      HStack(spacing: 6) { RadioButton("Another value"); LineEdit("3.2 µm").disabled() }
    }
    .id("E1")
    HStack(spacing: 8) { Head(title: "Faces"); Callout(2) }
    VStack(spacing: 0) {
      FaceRow(name: "Inner face"); FaceRow(name: "Wheel boss 1"); FaceRow(name: "Wheel boss 2"); FaceRow(name: "Wheel boss 3"); FaceRow(name: "Wheel boss 4"); FaceRow(name: "Bearing bore")
    }
    .background(.surface).border(.separator).id("E2")
    HBoxLayout { PushButton("Remove mark"); Spacer() }
    Spacer()
    HBoxLayout(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("OK", default: true) }
  }
  .padding(6).frame(maxHeight: .infinity)
} history: {
  Step(label: "Plate"); Step(label: "Ribs"); Step(label: "Fillets"); Step(label: "Machined · preview", state: "active")
  RollbackBar()
}
```

**States.**

- state nothing selected: → "Pick the faces that will be machined"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Finish | — | "Ra 0.8", "Ra 1.6", "Ra 3.2", "Ra 6.3" with "smooth as ground" to "visible tool marks", and "Another value" with a field for Ra in µm; Ra 3.2 is chosen at first |
| Faces list | marked faces | name and finish, with "Remove mark" below for the chosen one; hover highlights; empty it says "No face is marked yet · Click the faces in the model that a machine will cut to size"; a mark whose face is gone or changed stays in the list and says so |
| Tint and symbol | marked faces in the view | pale green with a small finish symbol |

</div>

**Entry and exit.**

- entry: select faces ▸ "Mark as machined", or start the tool and click the faces; from another workspace the tool goes to Model; OK marks them with the finish
- click a marked face again in the tool → removes its mark
- "Show machined faces" in the view menu → tint on or off; on at first
- choose a marked face in the list → the finish shows its own and changes it
- marks to check are said in the status bar, "1 machined face to check"; a click there opens the list

### SCR-MACH-05 Casting { #scr-mach-05 }

**Kind:** — · **Use cases:** [UC-MACH-02](#uc-mach-02) · **Status:** draft

**Purpose.** The main risk in casting is editing the wrong body (SRC-22#p20). The switch says which state is on screen, and two of the three cannot be edited.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/output"
@Screen(title: "cast side plate — HackCAD", id: "SCR-MACH-05", device: .wide)

AppWindow(type: "Machining", units: "mm · 0.01", selected: "Side plate pattern", hint: "Hover a colour to see what it does to the sand") tools: {
  ToolButton("Make pattern"); ToolButton("Draft check", checked: true); ToolButton("Machining allowance"); ToolButton("Shrink"); ToolButton("Core check")
} left: {
  Label("Model tree")
  TabWidget(selection: "Parts") {
    Tab("Parts") { TreeWidget { TreeWidgetItem("Side plate") { ProcessChip(process: "cast") }; TreeWidgetItem("Side plate pattern") { ProcessChip(process: "print", on: true) }.selected() } }
    Tab("Sketches") { Label("") }
  }
  .frame(maxHeight: .infinity)
  Label("Library")
  ListWidget { ListWidgetItem("Metal stock"); ListWidgetItem("Hardware"); ListWidgetItem("Bearings") }
} viewport: {
  ZStack(alignment: .topLeading) {
    Viewport(picture: "SCR-MACH-05/viewport.svg", cube: "shared/cube-iso.svg")
    HStack(spacing: 8) { Choice(items: ["Finished", "Pattern", "As-cast"], now: "Pattern").id("E1"); Callout(1) }.padding(14)
    Region(w: 272, h: 158).id("E4").padding(.leading, 618).padding(.top, 424)
  }
} right: {
  StepCard(title: "Casting", done: ["1 Make pattern"], now: "2 Draft check", next: ["3 Machining allowance", "4 Shrink", "5 Core check"])
  HStack(spacing: 8) { Callout(2); Head(title: "Make pattern") }
  FormLayout {
    FormRow("Metal:") { ComboBox(items: ["A356 aluminium"], currentText: "A356 aluminium") }
    FormRow("Mould:") { ComboBox(items: ["Green sand"], currentText: "Green sand") }
    FormRow("Parting face:") { LineEdit("Inner face") }
  }
  .id("E2")
  Separator()
  HStack(spacing: 8) { Callout(3); Head(title: "Draft check") }
  VStack(alignment: .leading, spacing: 4) {
    HStack(spacing: 7) { Image("SCR-MACH-05/green.svg").frame(width: 26, height: 16); Text("✓ Comes out cleanly") }
    HStack(spacing: 7) { Image("SCR-MACH-05/amber.svg").frame(width: 26, height: 16); Text("Might drag") }
    HStack(spacing: 7) { Image("SCR-MACH-05/red.svg").frame(width: 26, height: 16); Text("⚠ Will tear the sand") }
    HStack(spacing: 6) { PushButton("Add draft to red faces", default: true); LineEdit("2°").frame(width: 46) }
  }
  .id("E3")
  Separator()
  HStack(spacing: 8) { Callout(5); Head(title: "Machining allowance") }
  VStack(alignment: .leading, spacing: 4) {
    Text("Inner face, 4 wheel bosses, Bearing bore").foregroundStyle(.secondary)
    HStack(spacing: 6) { Text("Allowance"); LineEdit("2 mm").frame(width: 60); Spacer(); Text("Small holes:") }.frame(width: 262)
    ComboBox(items: ["Cast solid, drill later (under Ø12)"], currentText: "Cast solid, drill later (under Ø12)").frame(width: 262)
  }
  .id("E5")
  Separator()
  HStack(spacing: 8) { Callout(6); Head(title: "Shrink") }
  VStack(alignment: .leading, spacing: 4) {
    ComboBox(items: ["A356: 1.3 %"], currentText: "A356: 1.3 %").frame(width: 262)
    HStack(spacing: 6) { Text("Source: metal list").font(.caption).foregroundStyle(.secondary); Spacer(); PushButton("Use our measured value") }.frame(width: 262)
  }
  .id("E6")
  Separator()
  HStack(spacing: 8) { Callout(7); Head(title: "Core check") }
  VStack(alignment: .leading, spacing: 4) {
    Text("M5 hole, top edge")
    HStack(spacing: 10) { RadioButton("Drill after casting", checked: true); RadioButton("Sand core") }
    Text("A core is extra work; a small hole is quicker to drill").font(.caption).foregroundStyle(.secondary)
  }
  .id("E7")
  Spacer()
  HBoxLayout(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("OK", default: true) }
} history: {
  Step(label: "Plate"); Step(label: "Ribs"); Step(label: "Machined"); Step(label: "Fit"); Step(label: "Pattern"); Step(label: "Draft · preview", state: "active")
  RollbackBar()
}
```

**States.**

- state wrong face: the parting face is not flat → "Pick a flat face"
- state blocked edit: a pattern or as-cast face is dragged or edited → "Change the finished part; the pattern follows" with "Go to Finished"
- state no metal value: the metal has no shrink value → "No sourced value · Type your own"
- state mirrored copy: → amber "This mirrored copy needs its own pattern. Turn it round instead?" with "Rotate copy" and "Keep mirror"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| State switch | the cast part | "Finished · Pattern · As-cast"; each has its own colour and word in the view |
| Make pattern | — | "Metal" ("A356 aluminium"), "Mould" ("Green sand"), "Parting face", and an arrow for the pull direction |
| Draft check | pattern faces | green "Comes out cleanly", amber "Might drag", red "Will tear the sand", each with a hatch; "Add draft to red faces" with "2°" |
| Lift animation | — | a pattern lifting out of sand, shown on hover of a colour |
| Machining allowance | marked faces | list with "Allowance 2 mm"; "Small holes: Cast solid, drill later (under Ø12)" |
| Shrink | metal list | "A356: 1.3 %", its source, and "Use our measured value" |
| Core check | holes across the pull | per hole "Drill after casting" or "Sand core", with "A core is extra work; a small hole is quicker to drill" |

</div>

**Entry and exit.**

- entry: select a part ▸ "Casting" ▸ "Make pattern" (with the Casting tool set)
- the five steps are listed as a step card and tick off
- the switch changes what is shown, never what is stored

## UX requirements

### UXR-MACH-001 Standards are shown by name { #uxr-mach-001 }

Members check numbers against the chart on the wall. The app must say which chart it used.

| | Statement |
|---|---|
| C1 | Every value taken from a standard or a chart MUST show on hover where it comes from, such as "ISO 286-2" or "ISO 273, normal". |
| C2 | A value the member typed over MUST be marked as their own, with a way back to the standard one. |
| V1 | Hovering each result on the two screens names a source; typing over one shows the mark. |
