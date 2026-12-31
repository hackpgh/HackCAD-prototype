# Print tab

## Use cases

### UC-PRINT-01 Colour, lay out and check a multicolour print { #uc-print-01 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-PRINT-01](#scr-print-01), [SCR-PRINT-02](#scr-print-02) | [FL-PRINT-01](#fl-print-01) |

**Serves.** [F-PRT-2](../definition/features/prt.md#f-prt-2-colour-and-filament-slot-per-body-and-face), [F-PRT-3](../definition/features/prt.md#f-prt-3-print-prep-orient-supports-plate-packing) · **Satisfies.** F-PRT-2.AC1, F-PRT-2.AC2, F-PRT-2.AC3, F-PRT-2.AC4, F-PRT-2.AC5, F-PRT-3.AC1, F-PRT-3.AC2, F-PRT-3.AC3, F-PRT-3.AC4, F-PRT-3.AC5

**Goal.** Turn finished bodies into plates with the right colours and as little support as possible (SRC-15#p9 UC-12).

**Preconditions.**

1. The printer is chosen and the bodies fit it.

**Trigger.** The member opens the Print tab.

**Main success scenario.**

1. On SCR-PRINT-01 the member sets the material and colour of each slot in the Filaments list.
2. The member drags a filament onto each body, and, holding Shift, onto the raised text to give that face its own colour.
3. The member selects a body and clicks Orient; SCR-PRINT-02 shows the candidates side by side; the member uses one.
4. The member clicks Supports and reads where overhangs are.
5. The member clicks Pack ▸ Auto and checks the plates.
6. The member clicks Export 3MF.

**Alternatives and exceptions.**

- **2a** the printer has one slot → bodies are grouped by colour on separate plates and the member is told
- **4a** an overhang is red → the member orients the body again, or keeps it and lets the slicer add supports
- **5a** a body does not fit any plate → it stays off the plates, marked "too big", with Split for printing
- **5b** the project has variants → Pack variants uses the quantities of the variant table

**Postconditions and record.** Plates with colours, orientations and quantities are stored in the project and go to the slicer in one file.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-PRINT-02 Choose a printer and keep the part on its bed { #uc-print-02 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [DLG-PRINT-01](#dlg-print-01), [SCR-PRINT-01](#scr-print-01) | [FL-PRINT-02](#fl-print-02) |

**Serves.** [F-PRT-1](../definition/features/prt.md#f-prt-1-printer-profiles-clearances-bed-check) · **Satisfies.** F-PRT-1.AC1, F-PRT-1.AC2, F-PRT-1.AC3, F-PRT-1.AC4, F-PRT-1.AC5

**Goal.** Have the real printer's limits and gaps apply while designing.

**Preconditions.**

1. A project is open.

**Trigger.** The member starts a 3D print project, or clicks the printer chip.

**Main success scenario.**

1. In DLG-PRINT-01 the member picks the Prusa MK4 and clicks Use this printer.
2. The member goes on modelling; the status bar line of SCR-PRINT-01 (E6) is shown in the Model tab too.
3. The member makes the plate one cell larger; the line changes as the plate grows.

**Alternatives and exceptions.**

- **1a** the gaps of this printer were measured with a test print → the member clicks Edit clearances and saves them to their printers
- **3a** the body becomes too big → the line turns red with the excess and offers Split for printing

**Postconditions and record.** The project records the printer; fits and checks use it.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

## Flows

### FL-PRINT-01 From bodies to plates { #fl-print-01 }

Use case [UC-PRINT-01](#uc-print-01) · screens [SCR-PRINT-01](#scr-print-01), [SCR-PRINT-02](#scr-print-02)

**Flow chart.**

```mermaid
flowchart TD
  N1(["Open the Print tab"])
  N2{"Does every body fit the bed?"}
  N3["Split for printing, or turn the body"]
  N4["Give bodies and faces a filament"]
  N5["Compare orientations"]
  N6{"Red overhangs left?"}
  N7["Pack"]
  N8{"Did the model change?"}
  N9(["Export 3MF"]):::done
  N1 --> N2
  N2 -- "yes" --> N4
  N2 -- "no" --> N3
  N3 --> N2
  N4 --> N5
  N5 --> N6
  N6 -- "try another side" --> N5
  N6 -- "none, or accept supports" --> N7
  N7 --> N8
  N8 -- "yes, pack again" --> N7
  N8 -- "no" --> N9
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** Bodies loop back to orientation until the member accepts the supports that remain.

### FL-PRINT-02 Choose a printer and keep the part on its bed { #fl-print-02 }

Use case [UC-PRINT-02](#uc-print-02) · screens [DLG-PRINT-01](#dlg-print-01), [SCR-PRINT-01](#scr-print-01)

**Flow chart.**

```mermaid
flowchart TD
  N1(["The member starts a 3D print project, or clicks the printer chip"])
  N2["In DLG-PRINT-01 the member picks the Prusa MK4 and clicks Use this printer"]
  N3{"the gaps of this printer were measured with a test print?"}
  N4["The member goes on modelling; the status bar line of SCR-PRINT-01 (E6) is…"]
  N5["The member makes the plate one cell larger; the line changes as the plate…"]
  N6{"the body becomes too big?"}
  N7(["The project records the printer; fits and checks use it"]):::done
  N8(["the member clicks Edit clearances and saves them to their printers"]):::done
  N9(["the line turns red with the excess and offers Split for printing"]):::done
  N1 --> N2
  N2 --> N3
  N3 -- "yes" --> N8
  N3 -- "no" --> N4
  N4 --> N5
  N5 --> N6
  N6 -- "yes" --> N9
  N6 -- "no" --> N7
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** _Timing, concurrency, what happens when the app is closed mid-task._

## Screens

### DLG-PRINT-01 Printer picker and printer profile { #dlg-print-01 }

**Kind:** — · **Use cases:** [UC-PRINT-02](#uc-print-02) · **Status:** draft

**Purpose.**

Where a member says which printer they will use, and where the numbers behind fits live. Clearances are edited here and nowhere else, because they describe the machine and not the project.

As built, every card shows the picture of the 3D print project type; pictures of each kind of printer (the bed slinger and the enclosed printer of the mockup) are still to come. A member who saves changed clearances gets their own copy of that printer, which takes the place of the shipped or shared card in their list under the same name; the details then say "Your own profile". Only the gaps that changed are marked edited, with the day.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/output"
@Screen(title: "Printer", id: "DLG-PRINT-01", device: .fit, chrome: "windows", window: "dialog")

struct PrinterCard: View {
  var picture: String
  var name: String
  var bed: String
  var slots: String
  var selected: Bool = false
  var body: some View {
    HStack(spacing: 12) {
      Image(picture).resizable().frame(width: 84, height: 64)
      VStack(alignment: .leading, spacing: 3) { Text(name).bold(); Text(bed); Text(slots).foregroundStyle(.secondary) }
      Spacer()
      if selected { Text("✓").bold() }
    }
    .padding(8).frame(maxWidth: .infinity).background(.surface)
    .border(selected ? .blue : .separator, width: selected ? 3 : 1).cornerRadius(4)
  }
}

VStack(alignment: .leading, spacing: 14) {
  HStack(alignment: .top, spacing: 20) {
    VStack(alignment: .leading, spacing: 8) {
      HStack(spacing: 8) { Text("Printers").bold(); Callout(1) }
      VStack(spacing: 8) {
        PrinterCard(picture: "DLG-PRINT-01/bedslinger.svg", name: "Prusa MK4", bed: "250 × 210 × 220 mm · 1 slot", slots: "", selected: true)
        PrinterCard(picture: "DLG-PRINT-01/enclosed.svg", name: "Bambu P1S + AMS", bed: "256 × 256 × 256 mm · 4 slots", slots: "")
      }
      .id("E1")
    }
    .frame(width: 310)
    VStack(alignment: .leading, spacing: 8) {
      HStack(spacing: 8) { Text("Prusa MK4").bold(); Text("Your own profile").foregroundStyle(.secondary); Callout(2) }
      TableWidget(columns: ["Setting", "Value", "From"], rows: [["Build volume", "250 × 210 × 220 mm", "Prusa MK4 profile"], ["Nozzle", "0.4 mm", "Prusa MK4 profile"], ["Slots", "1", "Prusa MK4 profile"]]).id("E2")
      HStack(spacing: 8) { Text("Clearances").bold(); Callout(3) }.padding(.top, 8)
      TableWidget(columns: ["Clearance", "Value", "Name", "From"], rows: [
        ["Tight · press fits", "0.05 mm", "printer.press", "Prusa MK4 profile"],
        ["Normal · sliding fits", "0.15 mm", "printer.slip", "edited, 20 Dec"],
        ["Running · turning parts", "0.22 mm", "printer.run", "Prusa MK4 profile"],
        ["Loose · print-in-place hinges", "0.3 mm", "printer.hinge", "from Test fit, 3 Dec"],
        ["Clearance · drop-in parts", "0.25 mm", "printer.clear", "Prusa MK4 profile"]]).id("E3")
      HStack(spacing: 8) { PushButton("Edit clearances").id("E4"); Callout(4) }
    }
    .frame(width: 560)
  }
  HStack(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("Use this printer", default: true).state(.focused).id("E5"); Callout(5) }
}
.padding(16).frame(width: 924)
```

**States.**

- state no printer yet: the project has none → the list opens with nothing selected and the line "Pick the printer you will use. You can change it later."
- state read-only: a shipped or space profile → values are plain text; beside E4 "Saved as your own copy"
- state error: a value is empty, not a number or outside 0–2 mm → the field turns red with "Enter a gap between 0 and 2 mm" and Save is disabled

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Printer list | shipped, space and the member's own profiles | one card per printer with picture, name, and bed size and slots in one line ("250 × 210 × 220 mm · 1 slot"); single choice; the member's own copy of a printer takes the place of its card |
| Profile details | the selected profile | name, whose profile it is ("Comes with HackCAD", "A profile of the space", "Your own profile"), build volume, nozzle, slots, and where the numbers come from |
| Clearances table | the selected profile | rows "Tight · press fits" (printer.press), "Normal · sliding fits" (printer.slip), "Running · turning parts" (printer.run), "Loose · print-in-place hinges" (printer.hinge) and "Clearance · drop-in parts" (printer.clear), each with its value, its name and where it comes from: "Prusa MK4 profile", "edited, 20 Dec" or "from Test fit, 3 Dec" |
| Edit clearances | — | button; turns the values into fields; "Save to my printers" keeps them |
| Use this printer | — | default button |

</div>

**Entry and exit.**

- entry: "Printer" in search, or the bed-check message in the status bar (the printer chip of the Print tab comes with SCR-PRINT-01)
- double-click a card, or select it and press Enter → uses it and closes
- Esc or Cancel → closes with the project's printer unchanged; clearances saved before stay saved

### SCR-PRINT-01 Print tab { #scr-print-01 }

**Kind:** — · **Use cases:** [UC-PRINT-01](#uc-print-01), [UC-PRINT-02](#uc-print-02) · **Status:** draft

**Purpose.**

The place where bodies become plates. It appears in 3D print projects, or once any body is marked for printing. The slicer is the next stop, so this tab only decides what the slicer cannot know: colour, orientation, quantity and grouping. The quantity starts from Assembly, so that a newcomer who placed four feet gets four; a number that the member chose stays.

As built (#49) the Filaments and Bodies lists stand one above the other in the panel on the right, where the mockup has the Bodies list on the left; the left panel keeps the model tree until the other parts of the tab (plates, orientation, packing) come. The Filaments list also shows a slot above the printer's when a body still uses it, so that it can be moved. A click on a swatch opens the colour picker; the material is a choice in the row. Colours have no names, so a slot is named by its number and material.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/output"
@Screen(title: "flying toaster — HackCAD", id: "SCR-PRINT-01", device: .wide)

struct Plate: View {
  var picture: String
  var name: String
  var selected: Bool = false
  var body: some View {
    VStack(spacing: 3) { Image(picture).resizable().frame(width: 180, height: 92); if selected { Text(name).bold() } else { Text(name) } }
      .padding(5).background(.surface).border(selected ? .blue : .separator, width: selected ? 3 : 1).cornerRadius(3)
  }
}

AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], tab: "Print", type: "3D print", units: "mm · 0.01",
  selected: HStack(spacing: 8) { Text("✓ fits the Bambu P1S + AMS (256 × 256)").foregroundStyle(.green).id("E6"); Callout(6) },
  hint: "Drag a filament onto a body or face") tools: {
  HBoxLayout(spacing: 4) { ToolButton("Orient"); ToolButton("Supports"); ToolButton("Pack ▾"); ToolButton("Export 3MF") }.id("E4")
  Callout(4)
} left: {
  HBoxLayout { Callout(3); Label("Bodies") }
  Bodies().id("E3")
} viewport: {
  VStack(spacing: 8) {
    ZStack(alignment: .topTrailing) {
      Image("SCR-PRINT-01/viewport.svg").resizable().frame(width: 904, height: 540)
      Image("shared/cube-iso.svg").resizable().frame(width: 64, height: 64).padding(10)
    }
    HStack(spacing: 12) {
      Plate(picture: "SCR-PRINT-01/plate1.svg", name: "Plate 1 · PLA", selected: true)
      Plate(picture: "SCR-PRINT-01/plate2.svg", name: "Plate 2 · PLA")
      Plate(picture: "SCR-PRINT-01/plate3.svg", name: "Plate 3 · PETG")
    }
  }
  .frame(width: 904, height: 682).id("E5")
} right: {
  HBoxLayout { Callout(1); Label("Printer") }
  PushButton("Bambu P1S + AMS · 256 × 256 × 256 mm").frame(maxWidth: .infinity).id("E1")
  HBoxLayout { Callout(2); Label("Filaments") }.padding(.top, 8)
  Filaments().id("E2")
  Spacer()
} history: {
  Step(label: "Split"); Step(label: "Windows"); Step(label: "Wings"); Step(label: "Text: TOAST")
  RollbackBar()
}
```

**States.**

- state empty: no body has the print process → "Nothing to print yet · Mark a body as print in the model tree" with a button that goes to Model
- state too big: a body exceeds the build volume → red outline on the body; the panel offers "Split for printing" and "Orient"
- state overhangs shown: after Supports → faces over 45° are red and hatched; the panel says "Supports needed: 2 areas" or "Supports: none needed"
- state out of date: the model changed after packing → plates are dimmed with "The model changed · Pack again"
- state one slot: the printer has one slot and bodies use several colours → amber "This printer prints one colour at a time. Bodies are grouped by colour on separate plates."
- state parts placed: the project has placed parts → a line below the quantity of the body says "As placed in Assembly: ‹n›", "Assembly needs ‹n›" when the member chose another number, or "Not counted in Assembly" for a part that is not placed

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Printer chip | the project's printer | name and bed size; click opens DLG-PRINT-01 |
| Filaments list | one row per slot of the printer | slot number, material, colour swatch, "about 34 g"; the material and colour are chosen in the row |
| Bodies list | bodies with the print process | name, swatch, quantity, and "fits" or "too big"; the quantity is as often as the part is placed until the member chooses one |
| Toolbar | — | "Orient", "Supports", "Pack" with the choices "Auto" and "Pack variants", "Export 3MF" |
| Plate view | the packed plates | the bed to scale with its bodies in print colours; one thumbnail per plate with its material, "Plate 1 · PETG" |
| Bed check line | the last check | in the status bar: "fits the Prusa MK4 (250 × 210)" in green with a check mark, or "Baseplate is 44 mm too wide" in red with a warning triangle |

</div>

**Entry and exit.**

- entry: the Print tab, or Ctrl/Cmd and its number
- drag a filament's swatch from E2 onto a body → colours it, with Shift held onto a face → colours that face; the target is outlined while dragging
- right-click a body in E3 or in the view → its menu shows the slots as swatches with their number and material, "3 · PLA"
- "Pack" ▸ "Auto" → orients bodies that have no chosen orientation, then fills plates; Undo restores the previous plates
- drag a body on a plate → moves it; it cannot be dropped overlapping another or outside the bed

### SCR-PRINT-02 Compare orientations { #scr-print-02 }

**Kind:** — · **Use cases:** [UC-PRINT-01](#uc-print-01) · **Status:** draft

**Purpose.** Teaches what orientation does by showing two or more choices beside each other (UF-62). The recommended one is marked, never forced.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/output"
@Screen(title: "flying toaster — HackCAD", id: "SCR-PRINT-02", device: .wide)

struct Candidate: View {
  var picture: String
  var finish: String
  var supports: String
  var height: String
  var width: Int = 280
  var selected: Bool = false
  @ViewBuilder var mark: (some View)?
  var body: some View {
    HStack(alignment: .top, spacing: 8) {
      Image(picture).resizable().frame(width: 130, height: 84)
      VStack(alignment: .leading, spacing: 4) { Text("Finish: \(finish)"); Text("Supports: \(supports)"); Text("Height: \(height)"); mark }
      Spacer()
    }
    .padding(8).frame(width: width, height: 122).background(.surface).border(selected ? .blue : .separator, width: selected ? 3 : 1).cornerRadius(4)
  }
}

AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], tab: "Print", type: "3D print", units: "mm · 0.01", selected: "Body left selected", hint: "Press Enter to use the selected card") tools: {
  ToolButton("Orient", checked: true); ToolButton("Supports"); ToolButton("Pack ▾"); ToolButton("Export 3MF")
} left: {
  Label("Bodies")
  Bodies(first: true)
} viewport: {
  VStack(alignment: .leading, spacing: 8) {
    ZStack(alignment: .topTrailing) {
      Image("SCR-PRINT-02/viewport.svg").resizable().frame(width: 904, height: 436)
      Image("shared/cube-iso.svg").resizable().frame(width: 64, height: 64).padding(10)
    }
    VStack(alignment: .leading, spacing: 8) {
      HStack(spacing: 8) { Text("Compare orientations").bold(); Callout(1); Spacer(); PushButton("Pick a face").id("E5"); Callout(5) }
      HStack(alignment: .top, spacing: 10) {
        Candidate(picture: "SCR-PRINT-02/c0.svg", finish: "smooth", supports: "none", height: "58 mm", width: 308, selected: true) mark: {
          HStack(spacing: 8) { Text("✓ Recommended").bold().foregroundStyle(.green).id("E3"); Callout(3) }
        }
        Candidate(picture: "SCR-PRINT-02/c1.svg", finish: "fair", supports: "154 cm²", height: "115 mm")
        Candidate(picture: "SCR-PRINT-02/c2.svg", finish: "rough", supports: "143 cm²", height: "160 mm")
      }
      .id("E1")
      HStack(spacing: 8) { Text("Largest flat face down, no supports").id("E2"); Callout(2); Spacer(); PushButton("Use this", default: true).state(.focused).id("E4"); Callout(4) }
    }
    .padding(8)
  }
  .frame(width: 904, height: 682)
} right: {
  Label("Printer")
  PushButton("Bambu P1S + AMS · 256 × 256 × 256 mm").frame(maxWidth: .infinity)
  Label("Filaments").padding(.top, 8)
  Filaments()
  Spacer()
} history: {
  Step(label: "Split"); Step(label: "Windows"); Step(label: "Wings"); Step(label: "Text: TOAST")
  RollbackBar()
}
```

**States.**

- state comparing: candidates are being computed → cards appear one by one; the panel stays usable
- state only one way: the body has a single stable orientation → one card and "This is the only flat side"
- state no flat face: → cards use the most stable resting positions and say "No flat side · expect supports"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Candidate cards | two to six orientations of the selected body | each shows the body standing on the bed, "Finish: smooth / fair / rough", "Supports: none" or an area, and the height |
| Why line | the recommended candidate | one sentence, such as "Largest flat face down, no supports" |
| Recommended badge | the best candidate | on one card |
| Use this | the marked card | one button under the cards, grey until a card is marked; commits the marked card as one step of undo |
| Pick a face | — | the member clicks any flat face to lay it on the bed; it is added as the first card and marked |

</div>

**Entry and exit.**

- entry: select a body on the Print tab and click "Orient"
- hover a card → the main view turns the body to that orientation as a ghost
- a click (or Tab to it) marks a card, and the recommended one is marked when the cards appear; Enter, a double click or "Use this" uses the marked card; Esc keeps the orientation the body had

## UX requirements

### UXR-PRINT-001 Gaps are shown with a number and a plain word { #uxr-print-001 }

Plain words let a beginner choose; visible numbers let them learn (the "plain-word presets, numbers visible" pattern).

| | Statement |
|---|---|
| C1 | Every clearance, finish and support result MUST show a plain word and its number together, such as "Normal · 0.2 mm". |
| C2 | A check that fails MUST say by how much and offer the tool that fixes it. |
| V1 | A walk through the three items finds no number without a word, no word without a number, and no red state without an action. |
