# Export dialog

## Use cases

### UC-EXPORT-01 Export bodies to STL { #uc-export-01 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [DLG-EXPORT-01](#dlg-export-01) | [FL-EXPORT-01](#fl-export-01) |

**Serves.** [F-XCH-1](../definition/features/xch.md#f-xch-1-stl-export) · **Satisfies.** F-XCH-1.AC1, F-XCH-1.AC2, F-XCH-1.AC4, F-XCH-1.AC5

**Goal.** Get files that the slicer opens at the right size without repairs.

**Preconditions.**

1. The project has a finished body.

**Trigger.** The member selects the bodies to print, or none for all of them, and presses Ctrl/Cmd+E.

**Main success scenario.**

1. In DLG-EXPORT-01 the member chooses "STL"; "One file per body" is on.
2. The member chooses "Normal" and reads the triangle count and file size.
3. The member clicks "Export"; the files are saved beside the project.

**Alternatives and exceptions.**

- **1a** a body is larger than the bed → "Split for printing" opens the split tool
- **3a** a body is not closed → it is named and not exported; the others are
- **3b** files with those names exist → replace them or keep both

**Postconditions and record.** One closed mesh per body, named after the project and the body.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-EXPORT-02 Export a face or sketch for the laser or CNC { #uc-export-02 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [DLG-EXPORT-01](#dlg-export-01), [DLG-EXPORT-02](#dlg-export-02) | [FL-EXPORT-02](#fl-export-02) |

**Serves.** [F-XCH-4](../definition/features/xch.md#f-xch-4-dxf-svg-and-pdf-export) · **Satisfies.** F-XCH-4.AC1, F-XCH-4.AC3, F-XCH-4.AC4

**Goal.** Get a true-size file with closed outlines and with cuts and engraving kept apart.

**Preconditions.**

1. The project has a flat panel or a sketch.

**Trigger.** The member selects the panel's face and presses Ctrl/Cmd+E.

**Main success scenario.**

1. The member chooses "DXF" in DLG-EXPORT-01; DLG-EXPORT-02 opens with the profile "HackPGH laser".
2. The member checks that the outline is "Cut" and the labels are "Engrave".
3. The member reads "6 closed · 0 open" and, if needed, sets the kerf.
4. The member clicks "Export".

**Alternatives and exceptions.**

- **3a** a loop is open → the gap is shown; "Join" closes it
- **3b** a slot is narrower than the kerf → it is marked and the member changes the kerf or the slot

**Postconditions and record.** One file at true size, with each operation on its own layer or in its own colour.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-EXPORT-03 Send a multicolour print to the slicer { #uc-export-03 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [DLG-EXPORT-01](#dlg-export-01) | [FL-EXPORT-01](#fl-export-01) |

**Serves.** [F-XCH-2](../definition/features/xch.md#f-xch-2-3mf-with-colours-and-plates) · **Satisfies.** F-XCH-2.AC1, F-XCH-2.AC2, F-XCH-2.AC3, F-XCH-2.AC4

**Goal.** Slice without setting colours or plates again.

**Preconditions.**

1. Bodies have filament slots and lie on plates.

**Trigger.** The member clicks "Export 3MF" in the Print workspace.

**Main success scenario.**

1. DLG-EXPORT-01 opens with "3MF" chosen and "Open with" set to the printer's slicer.
2. The member clicks "Save and open".
3. The slicer opens with the same plates, colours and slots.

**Alternatives and exceptions.**

- **2a** the slicer is not found → the file is saved, and the member chooses the program or opens it by hand
- **1a** a body has no slot of its own while others have one → it uses slot 1 and the sheet says so before the export (DLG-EXPORT-01 S10); a body in slot 1 counts as one without a slot of its own

**Postconditions and record.** One .3mf file beside the project, open in the slicer; for PrusaSlicer one file per plate.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-EXPORT-04 Print a plan at true scale { #uc-export-04 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [DLG-EXPORT-01](#dlg-export-01), [DLG-EXPORT-03](#dlg-export-03) | [FL-EXPORT-01](#fl-export-01) |

**Serves.** [F-XCH-4](../definition/features/xch.md#f-xch-4-dxf-svg-and-pdf-export) · **Satisfies.** F-XCH-4.AC2, F-XCH-4.AC5

**Goal.** Get a PDF that can be measured with a ruler.

**Preconditions.**

1. The project has a drawing sheet.

**Trigger.** The member clicks "Export PDF" in the Drawing workspace.

**Main success scenario.**

1. DLG-EXPORT-03 shows each page and its scale.
2. The member chooses the sheets and clicks "Export PDF".

**Alternatives and exceptions.**

- **1a** a dimension lost its edge after a change → "Show me" opens it for review

**Postconditions and record.** A vector PDF with one page per sheet, at the scale named in the title block.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-EXPORT-05 Bring in a part or a mesh { #uc-export-05 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [DLG-EXPORT-04](#dlg-export-04), [DLG-EXPORT-05](#dlg-export-05) | [FL-EXPORT-03](#fl-export-03) |

**Serves.** [F-XCH-3](../definition/features/xch.md#f-xch-3-step-importexport-mesh-references) · **Satisfies.** F-XCH-3.AC1, F-XCH-3.AC2, F-XCH-3.AC3, F-XCH-3.AC4, F-XCH-3.AC5

**Goal.** Keep using earlier work from Fusion or Blender.

**Preconditions.**

1. A project is open and the member has the file.

**Trigger.** The member drops the file on the viewport or chooses File ▸ Import.

**Main success scenario.**

1. DLG-EXPORT-04 shows the size the file will have.
2. For a STEP file the member chooses "Part" or "Reference"; a mesh is always a reference.
3. The member clicks "Import"; the part appears at true size.

**Alternatives and exceptions.**

- **1a** the size looks wrong for a mesh → the member changes the file's units
- **1b** the file cannot be read → the reason is shown and nothing is added
- **3a** a reference stands in the wrong place → the member moves it with DLG-EXPORT-05

**Postconditions and record.** The part or reference is in the project, and the import can be undone.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

## Flows

### FL-EXPORT-01 Export and checks { #fl-export-01 }

Use case [UC-EXPORT-01](#uc-export-01), [UC-EXPORT-03](#uc-export-03), [UC-EXPORT-04](#uc-export-04) · screens [DLG-EXPORT-01](#dlg-export-01), [DLG-EXPORT-03](#dlg-export-03)

**Flow chart.**

```mermaid
flowchart TD
  N1(["Ctrl/Cmd+E"])
  N2["Choose format and options"]
  N3{"What kind of output?"}
  N4{"Does every body fit the bed?"}
  N5{"Split it?"}
  N6{"Is every mesh closed?"}
  N7["Name the open bodies and leave them out"]
  N8{"Can the files be written?"}
  N9(["Files saved; opened in the slicer if chosen"]):::done
  N10["Check pages and scale"]
  N11(["Split tool opens"]):::done
  N1 --> N2
  N2 --> N3
  N3 -- "STL or 3MF" --> N4
  N3 -- "PDF" --> N10
  N3 -- "STEP" --> N8
  N4 -- "yes or no printer" --> N6
  N4 -- "no" --> N5
  N5 -- "yes" --> N11
  N5 -- "export anyway" --> N6
  N6 -- "yes" --> N8
  N6 -- "no" --> N7
  N7 --> N8
  N8 -- "yes" --> N9
  N8 -- "no" --> N2
  N10 --> N8
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** Checks run before anything is written, and no partial file is ever left behind.

### FL-EXPORT-02 Cutting file check { #fl-export-02 }

Use case [UC-EXPORT-02](#uc-export-02) · screens [DLG-EXPORT-01](#dlg-export-01), [DLG-EXPORT-02](#dlg-export-02)

**Flow chart.**

```mermaid
flowchart TD
  N1(["Flat face or sketch chosen"])
  N2{"Are all loops closed?"}
  N3{"How big is the gap?"}
  N4["Join closes it without asking"]
  N5{"Close it with a line?"}
  N6{"Does the kerf fit everywhere?"}
  N7["Member ticks that open lines are exported as they are"]
  N8["Mark the contour that is too narrow"]
  N9(["File written at true size"]):::done
  N1 --> N2
  N2 -- "yes" --> N6
  N2 -- "no" --> N3
  N3 -- "under 0.01 mm" --> N4
  N3 -- "0.01 mm or more" --> N5
  N4 --> N6
  N5 -- "close it" --> N6
  N5 -- "leave it" --> N7
  N6 -- "yes" --> N9
  N6 -- "no" --> N8
  N7 --> N6
  N8 --> N6
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** Gaps of 0.001 mm or less are rounding noise and are joined without a mention.

### FL-EXPORT-03 Import a file { #fl-export-03 }

Use case [UC-EXPORT-05](#uc-export-05) · screens [DLG-EXPORT-04](#dlg-export-04), [DLG-EXPORT-05](#dlg-export-05)

**Flow chart.**

```mermaid
flowchart TD
  N1(["File chosen or dropped"])
  N2{"Can it be read?"}
  N3(["Reason shown; project unchanged"]):::done
  N4{"STEP or mesh?"}
  N5{"Part or reference?"}
  N6{"Does the file state its units?"}
  N7["Member confirms units from the size shown"]
  N8(["Editable body with one Import step"]):::done
  N9(["Grey, locked reference"]):::done
  N1 --> N2
  N2 -- "yes" --> N4
  N2 -- "no" --> N3
  N4 -- "STEP" --> N5
  N4 -- "mesh" --> N6
  N5 -- "part" --> N8
  N5 -- "reference" --> N9
  N6 -- "yes" --> N9
  N6 -- "no" --> N7
  N7 --> N9
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** 3MF states its units; STL and OBJ do not.

## Screens

### DLG-EXPORT-01 Export sheet { #dlg-export-01 }

**Kind:** — · **Use cases:** [UC-EXPORT-01](#uc-export-01), [UC-EXPORT-02](#uc-export-02), [UC-EXPORT-03](#uc-export-03), [UC-EXPORT-04](#uc-export-04) · **Status:** draft

**Purpose.**

One sheet for every export, opened the same way from every workspace. It offers only what makes sense for the selection and shows the result before writing it. Problems that would ruin a print are shown here rather than in the slicer.

The batch, by-process and bill-of-materials dialogs belong to the parameter, fabrication and assembly designs.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/output"
@Screen(title: "Export", id: "DLG-EXPORT-01", device: .fit, chrome: "windows", window: "dialog")

VStack(alignment: .leading, spacing: 14) {
  HStack(spacing: 8) {
    HStack(spacing: 10) { Text("3 bodies · Front, Back, Lid").bold(); Spacer(); PushButton("Change") }.id("E1"); Callout(1)
  }
  HStack(alignment: .top, spacing: 20) {
    FormLayout {
      FormRow("Format:") { Choice(items: ["STL", "3MF", "STEP", "DXF", "SVG", "PDF"], now: "STL").id("E2"); Callout(2) }
      FormRow("Quality:") { HStack(spacing: 8) { Choice(items: ["Draft", "Normal", "Fine"], now: "Normal"); Text("0.1 mm").foregroundStyle(.secondary) }.id("E3"); Callout(3) }
      FormRow("") { CheckBox("One file per body", checked: true).id("E4"); Callout(4) }
      FormRow("Units:") { HStack(spacing: 12) { RadioButton("Millimetres", checked: true); RadioButton("Inches") }.id("E5"); Callout(5) }
      FormRow("Save to:") {
        VStack(alignment: .leading, spacing: 5) {
          HStack(spacing: 5) { LineEdit("Documents/HackCAD/retro handheld").frame(width: 226); PushButton("…") }
          LineEdit("retro handheld-Front.stl").frame(width: 226)
          LineEdit("retro handheld-Back.stl").frame(width: 226)
          LineEdit("retro handheld-Lid.stl").frame(width: 226)
        }
        .id("E7")
        Callout(7)
      }
      FormRow("Open with:") { ComboBox(items: ["Bambu Studio", "PrusaSlicer", "Don't open"], currentText: "PrusaSlicer").frame(width: 160).id("E8"); Callout(8) }
    }
    .frame(width: 390)
    VStack(alignment: .leading, spacing: 8) {
      HStack(spacing: 8) { Text("Preview").bold(); Callout(6) }
      VStack(alignment: .leading, spacing: 6) {
        Image("DLG-EXPORT-01/preview.svg").resizable().frame(width: 400, height: 169)
        Text("4,812 triangles · 235 KB")
      }
      .id("E6")
    }
    .frame(width: 400)
  }
  HStack(spacing: 8) {
    Spacer()
    Callout(9)
    HStack(spacing: 8) {
      HStack(spacing: 0) { PushButton("Export"); PushButton("▾") }
      PushButton("Save and open", default: true).state(.focused)
    }
    .id("E9")
  }
}
.padding(16).frame(width: 844)
```

**States.**

- state nothing to export: no visible body that is made: a reference and a bought body are offered only when that one body alone was picked → "There's nothing to export yet. Reference parts are left out", and "Export" is disabled; with every body unticked it reads "Choose at least one body"; with a face or a sketch selected and no such body it reads "There's no body to export. DXF and SVG save the lines of what you selected"; when bodies are exported and references are among those chosen, a line still says "Reference parts are left out"
- state too large: a body exceeds the printer's bed → amber "Lid is 262 mm long; the Prusa MK4 bed is 250 mm" with "Split for printing", which closes the dialog and starts the Split tool on that body; at most four bodies are named, then "2 more are larger than the bed"
- state not closed: a body's mesh is open → red "Front isn't a closed solid. It is left out" with "Show me"; that body is not exported, nor one whose step failed: "Front is left out: ‹reason›"
- state working: → a progress bar per file with "Cancel", which stops the export and keeps the dialog open: "Cancelled. No file was written"
- state file exists: → "Replace 3 files?", or "Replace ‹name›?" for one, with "Replace", "Keep both" and "Cancel"; "Keep both" gives the new files the next free number, such as `-2`
- state slicer missing: → "Bambu Studio wasn't found. The files are saved in ‹folder›", or "Bambu Studio didn't start. The files are saved in ‹folder›", with "Choose the program…", which asks for the program, remembers it on this computer and opens the saved files with it; the files are saved either way
- state cannot write: → "Can't save to ‹folder›: ‹reason›" with "Choose another folder"; no partial file is left; without a folder it reads "Choose the folder for the files" with "Choose a folder"
- state done: → "3 files saved", or "‹name› saved" for one, with "Show in folder"; the dialog stays open and "Cancel" becomes "Close"
- state plain threads: STEP, and a body has threads that are only shown → "2 threads are plain holes in the file"
- state 3MF notes: 3MF, and the file differs from what the Print tab shows → one line each, such as "Front has no slot of its own, so it is printed from slot 1." when other bodies have slots of their own, "Pin is on no plate, so it is left out. Pack the plates again on the Print tab.", "The plates are out of date, so the 4 bodies lie side by side. Pack them again on the Print tab to use them." and "Shell uses slot 20, but slicers know 16 slots: its faces in slots over 16 keep the body's slot."; a note that names several bodies counts them first, such as "These 2 bodies are on no plate, so they are left out: Pin and Wing. Pack the plates again on the Print tab."

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| "What to export" line, such as "3 bodies · Front, Back, Lid" | the selection | with nothing selected, "Every visible body"; the "Change" button at the right folds out a list of the visible and selected bodies with check boxes under the line; a long line of names is shortened, with all of them in its tooltip |
| "Format" choice: "STL", "3MF", "STEP", "DXF", "SVG", "PDF" | the selection | only the formats valid for it; DXF and SVG continue in DLG-EXPORT-02, PDF in DLG-EXPORT-03, which is always enabled and offers a new drawing when there is none; DXF and SVG are shown but disabled, with a tip that says to select a flat face or one sketch or to right-click it ▸ Export for cutting, until a flat face, or one sketch and nothing else, is selected; as with a face, the other formats are then for every visible body; with "STEP" a second choice stands beside it, "AP242" at first or "AP214" |
| "Quality" choice "Draft", "Normal", "Fine" | — | STL and 3MF; the tolerance is shown beside it, always in millimetres; with STEP it is disabled and reads "exact" |
| "One file per body" check box | — | STL and STEP; on at first for STL and off for STEP, whose one file has every part once and each body at its place; off merges everything into one file; remembered for each format; with 3MF it is off and disabled, its tip saying "A 3MF file has every body once, on its plate; PrusaSlicer gets one file per plate" |
| "Units" choice "Millimetres" / "Inches" | — | STL only; millimetres at first; with STEP and 3MF it reads millimetres and is disabled, since those files are always in millimetres and say so |
| Preview with visible facets, triangle count and file size | the meshes | updates with E1, E3 and E4; the bodies from the front, right and above, each triangle flat with its sides as lines; the size is that of all files together; for STEP the line reads "12 faces · exact, in millimetres" and the picture shows the bodies as triangles all the same |
| "Save to" folder and file names | the project's folder and body names | names can be edited and keep what was typed; the folder has a "…" button; one row per file, or one for the merged file |
| "Open with" choice "Bambu Studio", "PrusaSlicer" or "Don't open" | the slicers HackCAD writes for | the printer profile's slicer at first, "Don't open" when the project has no printer or its printer names no slicer; a 3MF file is written for the slicer chosen here, else for the printer's, else for Bambu Studio; whether the slicer is installed is found out on "Save and open" (S6) |
| "Export" and "Save and open" buttons | — | "Save and open" when E8 names a slicer, disabled until then with the tip "Choose a slicer under Open with first"; Cancel stands left of them, and "Export" is the default button |

</div>

**Entry and exit.**

- entry: Ctrl/Cmd+E, File ▸ Export (both open DLG-EXPORT-03 instead while Drawing is open), "Export" in command search, or "Export" on any toolbar as the toolbars that have it are built; "Export 3MF" on the Print tab opens it with 3MF and the bodies marked for printing
- the arrow beside "Export" lists other outputs, such as "Batch…", "By process…" and "Bill of materials…"; each opens its own dialog; the arrow is left out until the first of them is built; Batch export is reached from the File menu, the search and the Variants tab instead, and the export by process (SCR-WOOD-09.E4) from the File menu and the search
- the last format, quality and folder are remembered for the project on this computer; the folder only while it exists
- "Show me" closes the sheet and frames the open edges in red with a warning triangle; they stay over everything, with a hint line, until Esc or a change of the bodies
- "Save and open" starts the slicer with all the written files once every one is complete, and does not wait for it; the program is the one chosen under S6, else the one installed in the usual place of each system; on macOS an app is started through `open`, so that one that runs already takes the files

### DLG-EXPORT-02 Cutting file options { #dlg-export-02 }

**Kind:** — · **Use cases:** [UC-EXPORT-02](#uc-export-02) · **Status:** draft

**Purpose.**

Where a flat face or sketch becomes a file for the laser or CNC. The check happens before the file is written, because an open outline is usually discovered at the machine.

"Leave out" and the tick in S4 are assumed. The sources say open loops are flagged, not what happens if the member continues.

**As built (#71).** The contours are numbered (Outline, Hole 1, Line 1, Engraving 1) rather than named after what they are, because a sketch has no names for its loops. The check mark is a mark of its own before the count. The dialog closes when the file is written; the choices are remembered for the project (I3). "Open with…" is shown disabled until a program can be chosen.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/output"
@Screen(title: "Cutting file options", id: "DLG-EXPORT-02", device: .fit, chrome: "windows", window: "dialog")

struct Contour: View {
  var line: String
  var name: String
  var now: String
  var body: some View {
    HStack(spacing: 8) {
      Image(line).frame(width: 30, height: 12)
      Text(name)
      Spacer()
      ComboBox(items: ["Cut", "Score", "Engrave", "Leave out"], currentText: now).frame(width: 96)
    }
    .padding(.horizontal, 6).padding(.vertical, 3)
  }
}

VStack(alignment: .leading, spacing: 14) {
  HStack(alignment: .top, spacing: 20) {
    VStack(alignment: .leading, spacing: 8) {
      HStack(spacing: 8) { Text("Preview").bold(); Callout(4) }
      Image("DLG-EXPORT-02/preview.svg").resizable().frame(width: 480, height: 308).id("E4")
      HStack(spacing: 8) { Text("✓ 6 closed · 0 open").foregroundStyle(.green).bold().id("E7"); Callout(7) }
    }
    .frame(width: 480)
    VStack(alignment: .leading, spacing: 10) {
      FormLayout {
        FormRow("Format:") { Choice(items: ["DXF", "SVG"], now: "DXF").id("E1"); Callout(1) }
        FormRow("DXF version:") { HStack(spacing: 8) { Choice(items: ["2000", "R12"], now: "2000"); CheckBox("Polylines") }.id("E2"); Callout(2) }
        FormRow("Profile:") { ComboBox(items: ["HackPGH laser", "Plain"], currentText: "HackPGH laser").frame(width: 150).id("E3"); Callout(3) }
        FormRow("Kerf:") { LineEdit("0.15 mm").frame(width: 80).id("E6"); Image("DLG-EXPORT-02/kerf.svg").frame(width: 30, height: 12); Callout(6) }
      }
      HStack(spacing: 8) { Text("Contours").bold(); Callout(5) }
      VStack(spacing: 0) {
        Contour(line: "DLG-EXPORT-02/cut.svg", name: "Outline", now: "Cut")
        Contour(line: "DLG-EXPORT-02/cut.svg", name: "Hole 1", now: "Cut")
        Contour(line: "DLG-EXPORT-02/cut.svg", name: "Hole 2", now: "Cut")
        Contour(line: "DLG-EXPORT-02/cut.svg", name: "Hole 3", now: "Cut")
        Contour(line: "DLG-EXPORT-02/score.svg", name: "Hole 4", now: "Score")
        Contour(line: "DLG-EXPORT-02/engrave.svg", name: "Hole 5", now: "Engrave")
      }
      .background(.surface).border(.separator).id("E5")
    }
    .frame(width: 300)
  }
  HStack(spacing: 8) { Spacer(); PushButton("Cancel"); HStack(spacing: 8) { PushButton("Open with…").disabled(); PushButton("Export", default: true).state(.focused) }.id("E8"); Callout(8) }
}
.padding(16).frame(width: 832)
```

**States.**

- state open loop: open ends at most 1 mm apart → the gap is drawn in red with its size; E7 turns red; "Join" appears; ends further apart are a line drawn so on purpose
- state small gaps: under 0.01 mm → "Join" closes them without asking
- state larger gap: 0.01 mm or more → "Close a 0.4 mm gap with a straight line?" with "Close it" and "Leave it"
- state export with open loops: → "1 open line will be exported as it is" must be ticked first
- state kerf too wide: the offset makes a contour vanish or cross itself → "‹contour›: the 2 mm slot is narrower than the cut." below the list, and the contour is drawn in red; contours that lie on each other or cross are named there too, without stopping the export
- state not flat: the chosen face is curved → "Pick a flat face or a sketch"; a missing sketch or a failed step is named the same way; the preview stays empty and "Export" is disabled

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| "Format" choice "DXF" / "SVG" | — | keeps the other options when changed; the format chosen in DLG-EXPORT-01, else the last one of the project, else the profile's |
| "DXF version" choice "2000" / "R12", and "Polylines" | — | DXF only, disabled for SVG; 2000 at first; "Polylines" writes splines and ellipses as short straight lines within 0.01 mm, as R12 always does |
| "Profile" choice, such as "HackPGH laser" or "Plain" | the export profiles | sets layers, colours and line widths |
| Preview of the outline at scale | the selected face or sketch | cut, score and engrave lines in their colours and line styles; the kerf offset dashed |
| Operation list: each contour with a sample of its line, its name and "Cut", "Score", "Engrave" or "Leave out" | the contours, named Outline, Hole 1, Line 1 or Engraving 1 in the order they are found | a click on a contour in the preview selects its row; outlines, holes and lines with a gap are proposed "Cut", other lines and engraved recesses "Engrave" |
| "Kerf" field, in mm from 0 to 5, with a sample of the dashed kerf line | the profile | the cut's width; 0 means no offset |
| Contour check, such as "6 closed · 0 open" | the outline | in green with a green check mark before it when all are closed; left-out contours are not counted |
| "Export" and "Open with…" buttons, beside Cancel | — | "Export" asks where to save, writes the file and closes the dialog; it is disabled, with the reason as its tip, while a contour is too narrow or open lines are not ticked; "Open with…" is disabled, its tip saying it comes in a later version |

</div>

**Entry and exit.**

- entry: DXF or SVG in DLG-EXPORT-01 with a flat face or one sketch selected, or right-click a face in the view or a sketch in the model tree ▸ "Export for cutting…"
- zoom and pan work in the preview; double-click fits it
- the choices (profile, format, version, polylines, kerf, folder and each contour's operation) are remembered for the project on this computer

### DLG-EXPORT-03 PDF options { #dlg-export-03 }

**Kind:** — · **Use cases:** [UC-EXPORT-04](#uc-export-04) · **Status:** draft

**Purpose.** The PDF is a faithful copy of the sheets at true scale. The only thing that can spoil it is the print dialog's "fit to page", so the advice is always visible.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/output"
@Screen(title: "PDF options", id: "DLG-EXPORT-03", device: .fit, chrome: "windows", window: "dialog")

VStack(alignment: .leading, spacing: 12) {
  HStack(spacing: 12) { Text("Sheets").bold(); HStack(spacing: 16) { RadioButton("This sheet"); RadioButton("All sheets", checked: true) }.id("E1"); Callout(1) }
  VStack(spacing: 8) {
    Image("DLG-EXPORT-03/page.svg").resizable().frame(width: 504, height: 396)
    HStack(spacing: 10) { PushButton("◀"); Text("Page 1 of 4"); PushButton("▶"); Spacer(); Text("1:4 on Letter").bold(); Callout(2) }
  }
  .id("E2")
  HStack(spacing: 8) {
    Text("Print at Actual size to keep the scale").id("E3"); Callout(3)
    Spacer()
    PushButton("Export PDF", default: true).state(.focused).id("E4"); Callout(4)
  }
}
.padding(16).frame(width: 536)
```

**States.**

- state no sheets: → "There's no drawing yet" with "New drawing", which opens DLG-DRAW-01; E1 and E2 are not there
- state dimension to review: a dimension lost its edge, or a geometric tolerance its face or datum → amber "1 dimension needs a look", "3 dimensions need a look", "1 tolerance needs a look" or "3 dimensions and tolerances need a look", with "Show me", which closes the dialog and selects the first of them on its sheet; exporting is still possible, without them; one whose edge only looks alike counts too
- state cannot write: the PDF is open in another program → "Close ‹file› in the other program, or save under another name"; when the folder takes no files, "Nothing can be saved in ‹folder›. Choose another folder"; the dialog stays open

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| "Sheets" choice "This sheet" / "All sheets" | the drawing | all at first; one PDF with a page per sheet; "This sheet" is the one open in Drawing, named in its tooltip |
| Page preview with the scale, such as "1:4 on Letter" | the sheets | arrows move through pages, from the first; the page is drawn as the file will have it |
| Line "Print at Actual size to keep the scale" | — | always shown |
| "Export PDF" button | — | the default button; asks where to save, writes the file, whose text can be searched, and closes the dialog; disabled, with the reason as its tooltip, until every page is drawn |

</div>

**Entry and exit.**

- entry: PDF in DLG-EXPORT-01, "Export PDF" in the Drawing workspace, Ctrl/Cmd+E or File ▸ Export while Drawing is open, or "Export PDF" in command search

### DLG-EXPORT-04 Import { #dlg-export-04 }

**Kind:** — · **Use cases:** [UC-EXPORT-05](#uc-export-05) · **Status:** draft

**Purpose.** The size in the first line catches the most common import mistake, wrong units, before the part is in the project. DXF and SVG import is part of sketching and decoration and has its own design.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/output"
@Screen(title: "Import", id: "DLG-EXPORT-04", device: .fit, chrome: "windows", window: "dialog")

VStack(alignment: .leading, spacing: 14) {
  HStack(spacing: 8) {
    HStack(spacing: 14) { Text("bracket.stl · 1 mesh").bold(); Text("80 × 40 × 12 mm") }.id("E1"); Callout(1)
  }
  FormLayout {
    FormRow("Bring in as:") {
      VStack(alignment: .leading, spacing: 4) {
        HStack(spacing: 14) { RadioButton("Part").disabled(); RadioButton("Reference", checked: true) }
        Text("A mesh has no exact faces to change").foregroundStyle(.secondary)
      }.id("E2")
      Callout(2)
    }
    FormRow("The file's units:") { ComboBox(items: ["Millimetres", "Inches"], currentText: "Millimetres").frame(width: 150).id("E3"); Callout(3) }
  }
  HStack(spacing: 8) { Text("Preview").bold(); Callout(4) }
  Image("DLG-EXPORT-04/preview.svg").resizable().frame(width: 516, height: 294).id("E4")
  HStack(spacing: 8) { Spacer(); HStack(spacing: 8) { PushButton("Cancel"); PushButton("Import", default: true).state(.focused) }.id("E5"); Callout(5) }
}
.padding(16).frame(width: 548)
```

**States.**

- state reading: → "Reading the file…" with a progress bar beside it, and "Cancel", which stops the reading at once
- state unreadable: → "Can't read ‹file›: ‹reason›"; nothing is added, and "Cancel" becomes "Close"
- state partly read: some faces could not be read → "2 of 140 faces couldn't be read" with "Import anyway" in place of "Import"; a body that is not closed, for that or another reason, is named with "1 body is not closed and comes in as a surface"
- state suspicious size: smaller than 1 mm or larger than 10 m → amber "That's very small. Are the units right?" or "That's very large. Are the units right?"
- state imported: → a Part joins the tree as one "Import" step; a Reference is grey, see-through and has a lock icon; an assembly gives one part per product, with one "Import" step for each place it has

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| File name and kind, such as "bracket.step · 1 part" | the file | with the size it will have, such as "80 × 40 × 12 mm", in the project's units; "2 parts, 5 bodies" when a part comes more than once, "1 mesh" for a mesh |
| "Bring in as": "Part" or "Reference" | the kind of file | STEP can be either; "Part" at first; a tooltip on each says what it is for; meshes are always "Reference", with the reason below it: "A mesh has no exact faces to change" |
| "The file's units" choice | the file | only for a mesh with no units, STL and OBJ; "Millimetres" at first, or "Inches"; E1's size and E4 update |
| Preview | the file | the bodies from the front, right and above, beside a 100 mm scale bar in the same scale; the bar takes at most four fifths of the width, so a small part is drawn small |
| "Import" and "Cancel" buttons | — | at the right; "Import" is the default button, disabled until the file is read |

</div>

**Entry and exit.**

- entry: File ▸ Import, or dropping a .step, .stp, .stl, .obj or .3mf file on the viewport; several dropped files are asked about one after the other, and a drop never takes the file away
- Import can be undone in one step, however many parts it brought

### DLG-EXPORT-05 Move a reference { #dlg-export-05 }

**Kind:** — · **Use cases:** [UC-EXPORT-05](#uc-export-05) · **Status:** draft

**Purpose.** Type where the zero point of the reference's file is in the project. It keeps the way it is turned. A mesh often has its zero point far from the shape, so this is how it gets beside the part that is to fit it.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/output"
@Screen(title: "Move a reference", id: "DLG-EXPORT-05", device: .fit, chrome: "windows", window: "dialog")

VStack(alignment: .leading, spacing: 10) {
  Text("Move a reference").bold()
  Text("Where the zero point of the file is in the project").foregroundStyle(.secondary)
  HStack(spacing: 8) {
    FormLayout {
      FormRow("X") { LineEdit("20").frame(width: 230) }
      FormRow("Y") { LineEdit("0").frame(width: 230) }
      FormRow("Z") { LineEdit("-12").frame(width: 230) }
    }.id("E1")
    Callout(1)
  }
  HStack(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("Move", default: true).id("E2"); Callout(2) }
}
.padding(16).frame(width: 340)
```

**States.**

- state refused: a field holds something that is not a length → the reason stands in amber under the fields, the focus goes back to that field, and nothing moves
- state unchanged: the fields equal the place now → Move only closes, without a step

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Position group | the reference's place | three fields with the letters X, Y and Z at their left: where the zero point of the file is in the project, in the project's units; the caption above says so |
| "Move" button | fixed label | the default button, at the right, with a Cancel button left of it |

</div>

**Entry and exit.**

- entry: "Move…" in the right-click menu of a reference in the model tree, or a double-click on its Import step in the history strip
- Move changes the place as one undo step and keeps the way the reference is turned; sketches and parts made on it are rebuilt; Esc or Cancel changes nothing

## UX requirements


