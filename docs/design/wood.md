# Woodworking tools and plans

## Use cases

### UC-WOOD-01 From stock to a tested bookshelf { #uc-wood-01 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-WOOD-01](#scr-wood-01), [SCR-WOOD-02](#scr-wood-02), [SCR-WOOD-03](#scr-wood-03), [SCR-WOOD-04](#scr-wood-04) | [FL-WOOD-01](#fl-wood-01) |

**Serves.** [F-WOOD-1](../definition/features/wood.md#f-wood-1-stock-library), [F-WOOD-2](../definition/features/wood.md#f-wood-2-cut-parts-from-stock-with-grain), [F-WOOD-3](../definition/features/wood.md#f-wood-3-joinery), [F-WOOD-8](../definition/features/wood.md#f-wood-8-test-fit-and-exploded-build-order) · **Satisfies.** F-WOOD-1.AC1, F-WOOD-1.AC2, F-WOOD-1.AC3, F-WOOD-1.AC5, F-WOOD-1.AC6, F-WOOD-2.AC1, F-WOOD-2.AC2, F-WOOD-2.AC4, F-WOOD-3.AC1, F-WOOD-3.AC3, F-WOOD-3.AC4, F-WOOD-3.AC5, F-WOOD-8.AC1, F-WOOD-8.AC2, F-WOOD-8.AC3, F-WOOD-8.AC4

**Goal.** Build from real stock, with joints that fit (SRC-15#p9 UC-11, first half).

**Preconditions.**

1. A Woodworking project is open.

**Trigger.** The member opens the Sheet goods shelf.

**Main success scenario.**

1. On SCR-WOOD-01 the member clicks Use this stock on 3/4 in plywood.
2. On SCR-WOOD-02 the member cuts two sides and a shelf, typing sizes and choosing the grain.
3. The member places the shelf between the sides, selects a side and the shelf, and opens SCR-WOOD-03.
4. The member chooses Dado; both parts change in the preview; the member presses Enter.
5. The member opens Test fit, which has already run; SCR-WOOD-04 reads "All joints fit".
6. The member plays the build order in the exploded view.

**Alternatives and exceptions.**

- **2a** the part is larger than the sheet → red outline with the sheet's size; the part is not made
- **4a** the two parts do not meet → both are outlined in amber and the panel says how far apart they are
- **5a** a gap or overlap is found → an outline with its size, amber for a gap, red and hatched for an overlap; Fix fit closes it, or the member edits the part
- **1a** the sheet at hand measures otherwise → the member saves the measured size on SCR-WOOD-01, and Reset to library takes it back

**Postconditions and record.** Parts with stock, grain and joints, and a build order, ready for the cut list.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-WOOD-02 Cabinet with drawers, and a wide top { #uc-wood-02 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [DLG-WOOD-01](#dlg-wood-01), [SCR-WOOD-05](#scr-wood-05) | [FL-WOOD-02](#fl-wood-02) |

**Serves.** [F-WOOD-4](../definition/features/wood.md#f-wood-4-cabinet-drawers-glue-up-mill-to) · **Satisfies.** F-WOOD-4.AC1, F-WOOD-4.AC2, F-WOOD-4.AC3, F-WOOD-4.AC4, F-WOOD-4.AC5, F-WOOD-4.AC6

**Goal.** Get all panels of a cabinet, its drawers or a glued top from a few sizes.

**Preconditions.**

1. The project has a sheet stock, and a lumber stock for the top.

**Trigger.** The member clicks Cabinet.

**Main success scenario.**

1. In DLG-WOOD-01 the member types width, depth and height, and clicks OK.
2. The member hovers the panel list and sees each panel light up.
3. With the cabinet selected the member clicks Add drawers (DLG-WOOD-01); sets 3, Graduated and the slides.
4. The member clicks Panel from boards; in SCR-WOOD-05 sets 44 × 22 and boards about 5 1/2 in.

**Alternatives and exceptions.**

- **1a** a panel must differ → Edit panel changes only that one
- **3a** the slides are too long → the next shorter one is offered
- **1b** the size leaves no room inside → it is refused with the smallest size that works, and the member types another

**Postconditions and record.** Panels, boxes, fronts and boards, each a part with its stock, follow the sizes given.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-WOOD-03 Design a turned leg and print its template { #uc-wood-03 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-WOOD-06](#scr-wood-06), [DLG-WOOD-02](#dlg-wood-02) | [FL-WOOD-03](#fl-wood-03) |

**Serves.** [F-WOOD-5](../definition/features/wood.md#f-wood-5-turning-profile-and-11-template) · **Satisfies.** F-WOOD-5.AC1, F-WOOD-5.AC2, F-WOOD-5.AC3, F-WOOD-5.AC4

**Goal.** Draw a leg in diameters, and take it to the lathe at full size.

**Preconditions.**

1. A square blank stands in the model.

**Trigger.** The member clicks the blank's face ▸ Sketch ▸ Turning profile.

**Main success scenario.**

1. On SCR-WOOD-06 the member draws half the outline beside the centre line; the ghost shows the rest.
2. The member adds diameters and stations.
3. The member types 5 in Keep square above and clicks Revolve leg.
4. The member opens DLG-WOOD-02 and clicks Print.
5. The member reads the reminder, continues, and chooses Actual size in the print window.

**Alternatives and exceptions.**

- **2a** a diameter is larger than the blank → it turns red with the blank's size
- **5a** the printed square does not measure 1 in → the member prints again at actual size

**Postconditions and record.** A leg in the model, and a paper template with stations.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-WOOD-04 Inlay a compass rose { #uc-wood-04 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-WOOD-07](#scr-wood-07) | [FL-WOOD-04](#fl-wood-04) |

**Serves.** [F-WOOD-6](../definition/features/wood.md#f-wood-6-inlay) · **Satisfies.** F-WOOD-6.AC1, F-WOOD-6.AC2, F-WOOD-6.AC3

**Goal.** Set a shape of one wood into another.

**Preconditions.**

1. A closed shape lies on a face.

**Trigger.** The member selects the shape and clicks Inlay.

**Main success scenario.**

1. On SCR-WOOD-07 the member sets the depth, the insert's stock and the fit.
2. The member hovers the minimum inside radius and sees which bit sets it.
3. The member clicks OK; the pocket and the insert appear.

**Alternatives and exceptions.**

- **1a** the shape is open → the gap is marked and OK is disabled
- **2a** a detail is finer than the bit → it is marked, and the member enlarges the shape or accepts the loss

**Postconditions and record.** A pocket and a matching insert, both marked CNC.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-WOOD-05 Cut list, shopping and plans { #uc-wood-05 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-WOOD-01](#scr-wood-01), [SCR-WOOD-08](#scr-wood-08), [DLG-WOOD-03](#dlg-wood-03) | [FL-WOOD-05](#fl-wood-05) |

**Serves.** [F-WOOD-1](../definition/features/wood.md#f-wood-1-stock-library), [F-WOOD-2](../definition/features/wood.md#f-wood-2-cut-parts-from-stock-with-grain), [F-WOOD-7](../definition/features/wood.md#f-wood-7-plans-cut-list-lumber-order-sheet-layout) · **Satisfies.** F-WOOD-1.AC4, F-WOOD-2.AC3, F-WOOD-2.AC5, F-WOOD-7.AC1, F-WOOD-7.AC2, F-WOOD-7.AC3, F-WOOD-7.AC4, F-WOOD-7.AC5, F-WOOD-7.AC6

**Goal.** Leave for the lumber yard and the shop with the right papers (SRC-15#p9 UC-11, second half).

**Preconditions.**

1. The parts are cut from stock.

**Trigger.** The member clicks Cut list.

**Main success scenario.**

1. On SCR-WOOD-01, earlier, the member set Mill to for rough boards.
2. On SCR-WOOD-08 the member checks the list and turns on Rough sizes.
3. The member opens Lumber order and picks the grade.
4. The member opens Sheet layout and checks kerf and grain.
5. The member opens DLG-WOOD-03, looks over the sheets and exports the PDF.

**Alternatives and exceptions.**

- **2a** a part has no stock → its row is amber; the member picks one
- **4a** a part does not fit a sheet → it is listed in red with its size

**Postconditions and record.** A cut list, an order, sheet layouts and plans that match the model.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-WOOD-06 One project, several shops { #uc-wood-06 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-WOOD-09](#scr-wood-09) | [FL-WOOD-06](#fl-wood-06) |

**Serves.** [F-FAB-1](../definition/features/fab.md#f-fab-1-fabrication-process-per-part) · **Satisfies.** F-FAB-1.AC1, F-FAB-1.AC2, F-FAB-1.AC3, F-FAB-1.AC4, F-FAB-1.AC5

**Goal.** Send each part to the machine that makes it.

**Preconditions.**

1. The project has bodies made in different ways; each got a process when it was made, from the project type, the library entry or the body it came from.

**Trigger.** The member clicks the chip of a body.

**Main success scenario.**

1. On SCR-WOOD-09 the member chooses laser for the acrylic face.
2. The member filters the tree by print to check nothing is missing.
3. The member clicks File ▸ Export by process and reads the groups.
4. The member clicks Export all.

**Alternatives and exceptions.**

- **3a** a body is in the wrong group → clicking its row selects it, and its chip can be changed there
- **4a** a group cannot be written → the others are, and the message names the group and the reason

**Postconditions and record.** A folder with one folder per process.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

## Flows

### FL-WOOD-01 Join, test, fix { #fl-wood-01 }

Use case [UC-WOOD-01](#uc-wood-01) · screens [SCR-WOOD-01](#scr-wood-01), [SCR-WOOD-02](#scr-wood-02), [SCR-WOOD-03](#scr-wood-03), [SCR-WOOD-04](#scr-wood-04)

**Flow chart.**

```mermaid
flowchart TD
  N1(["Select two parts that meet"])
  N2{"Does the joint suit them?"}
  N3["Choose the joint and its sizes"]
  N4["Both parts change"]
  N5{"Does Test fit find a gap or overlap?"}
  N6{"How to repair it?"}
  N7["Change the part's size"]
  N8(["All joints fit"]):::done
  N1 --> N2
  N2 -- "yes" --> N3
  N2 -- "no, pick others" --> N1
  N3 --> N4
  N4 --> N5
  N5 -- "yes" --> N6
  N5 -- "no" --> N8
  N6 -- "Fix fit" --> N5
  N6 -- "Edit the part" --> N7
  N7 --> N5
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** The loop closes on the test, never on the edit.

### FL-WOOD-02 Cabinet with drawers, and a wide top { #fl-wood-02 }

Use case [UC-WOOD-02](#uc-wood-02) · screens [DLG-WOOD-01](#dlg-wood-01), [SCR-WOOD-05](#scr-wood-05)

**Flow chart.**

```mermaid
flowchart TD
  N1(["The member clicks Cabinet"])
  N2["In DLG-WOOD-01 the member types width, depth and height, and clicks OK"]
  N3{"a panel must differ?"}
  N4["The member hovers the panel list and sees each panel light up"]
  N5["With the cabinet selected the member clicks Add drawers; sets 3, Graduated and the slides"]
  N6{"the slides are too long?"}
  N7["The member clicks Panel from boards; in SCR-WOOD-05 sets 44 × 22 and boards…"]
  N8(["Panels, boxes, fronts and boards, each a part with its stock, follow the…"]):::done
  N9(["Edit panel changes only that one"]):::done
  N10(["the next shorter one is offered"]):::done
  N11{"no room inside?"}
  N12["It is refused with the smallest size that works; the member types another"]
  N1 --> N2
  N2 --> N11
  N3 -- "yes" --> N9
  N3 -- "no" --> N4
  N4 --> N5
  N5 --> N6
  N6 -- "yes" --> N10
  N6 -- "no" --> N7
  N7 --> N8
  N11 -- "yes" --> N12
  N11 -- "no" --> N3
  N12 --> N2
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** _Timing, concurrency, what happens when the app is closed mid-task._

### FL-WOOD-03 Design a turned leg and print its template { #fl-wood-03 }

Use case [UC-WOOD-03](#uc-wood-03) · screens [SCR-WOOD-06](#scr-wood-06), [DLG-WOOD-02](#dlg-wood-02)

**Flow chart.**

```mermaid
flowchart TD
  N1(["The member clicks the blank's face ▸ Sketch ▸ Turning profile"])
  N2["On SCR-WOOD-06 the member draws half the outline beside the centre line; the…"]
  N3["The member adds diameters and stations"]
  N4{"a diameter is larger than the blank?"}
  N5["The member types 5 in Keep square above and clicks Revolve leg"]
  N6["The member opens DLG-WOOD-02 and clicks Print"]
  N7["The member reads the reminder, continues, and chooses Actual size in the…"]
  N8{"the printed square does not measure 1 in?"}
  N9(["A leg in the model, and a paper template with stations"]):::done
  N10(["it turns red with the blank's size"]):::done
  N11(["the member prints again at actual size"]):::done
  N1 --> N2
  N2 --> N3
  N3 --> N4
  N4 -- "yes" --> N10
  N4 -- "no" --> N5
  N5 --> N6
  N6 --> N7
  N7 --> N8
  N8 -- "yes" --> N11
  N8 -- "no" --> N9
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** _Timing, concurrency, what happens when the app is closed mid-task._

### FL-WOOD-04 Inlay a compass rose { #fl-wood-04 }

Use case [UC-WOOD-04](#uc-wood-04) · screens [SCR-WOOD-07](#scr-wood-07)

**Flow chart.**

```mermaid
flowchart TD
  N1(["The member selects the shape and clicks Inlay"])
  N2["On SCR-WOOD-07 the member sets the depth, the insert's stock and the fit"]
  N3{"the shape is open?"}
  N4["The member hovers the minimum inside radius and sees which bit sets it"]
  N5{"a detail is finer than the bit?"}
  N6["The member clicks OK; the pocket and the insert appear"]
  N7(["A pocket and a matching insert, both marked CNC"]):::done
  N8(["the gap is marked and OK is disabled"]):::done
  N9(["it is marked, and the member enlarges the shape or accepts the loss"]):::done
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

### FL-WOOD-05 Cut list, shopping and plans { #fl-wood-05 }

Use case [UC-WOOD-05](#uc-wood-05) · screens [SCR-WOOD-01](#scr-wood-01), [SCR-WOOD-08](#scr-wood-08), [DLG-WOOD-03](#dlg-wood-03)

**Flow chart.**

```mermaid
flowchart TD
  N1(["The member clicks Cut list"])
  N2["On SCR-WOOD-01, earlier, the member set Mill to for rough boards"]
  N3["On SCR-WOOD-08 the member checks the list and turns on Rough sizes"]
  N4{"a part has no stock?"}
  N5["The member opens Lumber order and picks the grade"]
  N6["The member opens Sheet layout and checks kerf and grain"]
  N7{"a part does not fit a sheet?"}
  N8["The member opens DLG-WOOD-03, looks over the sheets and exports the PDF"]
  N9(["A cut list, an order, sheet layouts and plans that match the model"]):::done
  N10(["its row is amber; the member picks one"]):::done
  N11(["it is listed in red with its size"]):::done
  N1 --> N2
  N2 --> N3
  N3 --> N4
  N4 -- "yes" --> N10
  N4 -- "no" --> N5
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

### FL-WOOD-06 One project, several shops { #fl-wood-06 }

Use case [UC-WOOD-06](#uc-wood-06) · screens [SCR-WOOD-09](#scr-wood-09)

**Flow chart.**

```mermaid
flowchart TD
  N1(["The member clicks the chip of a body"])
  N2["On SCR-WOOD-09 the member chooses laser for the acrylic face"]
  N3["The member filters the tree by print to check nothing is missing"]
  N4["The member clicks File ▸ Export by process and reads the groups"]
  N5{"a body is in the wrong group?"}
  N6["The member clicks Export all"]
  N7{"a group cannot be written?"}
  N8(["A folder with one folder per process"]):::done
  N9(["clicking its row selects it, and its chip can be changed there"]):::done
  N10(["the others are, and the message names the group and the reason"]):::done
  N1 --> N2
  N2 --> N3
  N3 --> N4
  N4 --> N5
  N5 -- "yes" --> N9
  N5 -- "no" --> N6
  N6 --> N7
  N7 -- "yes" --> N10
  N7 -- "no" --> N8
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** _Timing, concurrency, what happens when the app is closed mid-task._

## Screens

### DLG-WOOD-01 Cabinet and Drawers { #dlg-wood-01 }

**Kind:** — · **Use cases:** [UC-WOOD-02](#uc-wood-02) · **Status:** draft

**Purpose.**

Three numbers in, five panels out, and a list that shows what was made (UF-02).

The two tools stand in the Properties, as every other tool does, so that the ghost in the view stays in sight while the sizes are typed; the list of panels stands in the properties of any part of the cabinet. The picture shows the three of them side by side; in the window one is there at a time.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/wood"
@Screen(title: "Cabinet and Drawers: the Properties", id: "DLG-WOOD-01", device: .fit)

// The Properties of the window while `when` holds.
struct Side: View {
  var when: String
  @ViewBuilder var content: some View
  var body: some View {
    VStack(alignment: .leading, spacing: 6) {
      Text(when).font(.caption).foregroundStyle(.secondary)
      Label("Properties")
      VStack(alignment: .leading, spacing: 10) { content; Spacer() }
        .padding(8).frame(width: 300, height: 660).background(.background).border(.separator)
    }
  }
}

// A panel of the cabinet with its two buttons.
struct PanelRow: View {
  var name: String
  var body: some View {
    HStack(spacing: 6) { Text(name); Spacer(); PushButton("Edit joint"); PushButton("Edit panel") }
      .frame(maxWidth: .infinity)
  }
}

HBoxLayout(spacing: 18) {
  Side(when: "The tool Cabinet") {
    Text("Cabinet").font(.headline)
    HStack(spacing: 8) { Text("Outside size").bold(); Callout(1) }
    FormLayout {
      FormRow("Width") { LineEdit("21 in").state(.focused) }
      FormRow("Depth") { LineEdit("26 in") }
      FormRow("Height") { LineEdit("27 in") }
    }
    .id("E1")
    HStack(alignment: .top, spacing: 8) {
      VStack(alignment: .leading, spacing: 6) {
        Text("Joinery   Dado and rabbet")
        Text("Back   1/4 in, in a groove")
        Text("Made from 3/4 in birch plywood")
      }
      .id("E2")
      Callout(2)
    }
    Spacer()
    HBoxLayout(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("OK", default: true) }
  }
  Side(when: "A part of the cabinet is selected") {
    Text("3/4 in birch plywood")
    Text("Finished 20.08 in × 26 in × 0.71 in")
    HStack(spacing: 8) { Text("Cabinet 1").bold(); Callout(3) }
    VStack(alignment: .leading, spacing: 6) {
      PanelRow(name: "Top"); PanelRow(name: "Bottom"); PanelRow(name: "Left side"); PanelRow(name: "Right side"); PanelRow(name: "Back")
    }
    .id("E3")
    Text("Top").bold()
    FormLayout {
      FormRow("Sheet") { ComboBox(items: ["3/4 in birch plywood"], currentText: "3/4 in birch plywood") }
      FormRow("") { PushButton("Other sheets") }
      FormRow("Front edge") { LineEdit("0 in") }
      FormRow("Finished") { Label("20.08 in × 26 in × 0.71 in") }
    }
    HStack(spacing: 8) { PushButton("Change size"); PushButton("Add drawers") }
  }
  Side(when: "The tool Drawers") {
    Text("Drawers").font(.headline)
    Text("In Cabinet 1")
    VStack(alignment: .leading, spacing: 6) {
      HStack(spacing: 6) { Label("Drawers"); SpinBox(value: 3).frame(width: 60); Callout(4) }
      Text("Heights").bold()
      HStack(alignment: .top, spacing: 8) {
        PictureChoice(picture: "DLG-WOOD-01/even.svg", name: "Even", width: 130)
        PictureChoice(picture: "DLG-WOOD-01/graduated.svg", name: "Graduated", width: 130, selected: true)
      }
    }
    .id("E4")
    HStack(spacing: 8) { Label("Slides"); ComboBox(items: ["Longest that fits: 24 in", "22 in, 1/2 in gap"], currentText: "22 in, 1/2 in gap").id("E5"); Callout(5) }
    VStack(alignment: .leading, spacing: 6) {
      HStack(spacing: 8) { Text("Fronts").bold(); Callout(6) }
      HStack(alignment: .top, spacing: 8) {
        PictureChoice(picture: "DLG-WOOD-01/overlay.svg", name: "Overlay", width: 130, selected: true)
        PictureChoice(picture: "DLG-WOOD-01/inset.svg", name: "Inset", width: 130)
      }
      Text("Boxes   1/2 in, rabbet joints")
    }
    .id("E6")
    HStack(alignment: .top, spacing: 6) { Image("DLG-WOOD-01/section.svg").resizable().frame(width: 250, height: 130).id("E7"); Callout(7) }
    Spacer()
    HBoxLayout(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("OK", default: true) }
  }
}
.padding(16)
```

**States.**

- state no sheet stock: → "Pick a sheet stock first" with a button to the shelf
- state too small: the inside would be 0 or less → the field is red and the reason above "OK" gives the smallest size that works, such as "No room inside: the width must be more than 1.42 in"
- state slides too long: → "22 in slides need 22 1/2 in inside; this cabinet has 20" and the next shorter slide is offered as a button, "Use 18 in slides"; like every refusal it stands above "OK", outside the part that scrolls

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Outside size | — | "Width", "Depth", "Height"; any field takes a formula |
| Joinery and Back | — | "Dado and rabbet"; "1/4 in, in a groove"; the line under them names the sheet, "Made from 3/4 in birch plywood" |
| Panel list | a part of the cabinet is selected, as after OK | "Top", "Bottom", "Left side", "Right side", "Back", each with "Edit joint" and "Edit panel"; under them "Change size" and "Add drawers"; a selected part of a drawer adds its own row, and the second button edits the drawers once the cabinet has them |
| Drawers: Count and Heights | — | a number from 1 to 12; "Even" or "Graduated" as pictures; the tip of "Graduated" says that the smallest is on top |
| Drawers: Slides | the project's slides and the Hardware shelf | "Longest that fits: 24 in", then each length, such as "22 in, 1/2 in gap" |
| Drawers: Boxes and Fronts | — | "1/2 in, rabbet joints"; "Overlay" or "Inset" as pictures |
| Section picture | the opening, seen from above | always drawn, each gap labelled, such as "1/2 in slide gap" and "3/8 in overlay"; it shows the fronts under the pointer, or else the chosen ones |

</div>

**Entry and exit.**

- entry: "Cabinet" in the toolbar; click a cabinet, or select it, ▸ "Drawers" in the toolbar, or "Add drawers" under E3
- hover a row of E3 → that panel is highlighted in the view
- Edit panel → opens the panel's sheet, front edge and finished size under the list; the cabinet keeps its other panels
- "Change size", or the button for the drawers once there are some → opens the tool of that step with its values; every panel and drawer follows, and a change made to one panel is kept

### DLG-WOOD-02 Turning template { #dlg-wood-02 }

**Kind:** — · **Use cases:** [UC-WOOD-03](#uc-wood-03) · **Status:** draft

**Purpose.** The reminder comes before the print window, the only place where scaling can go wrong.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/wood"
@Screen(title: "Turning template", id: "DLG-WOOD-02", device: .fit, chrome: "windows", window: "dialog")

VBoxLayout(spacing: 14) {
  HStack(spacing: 10) {
    Label("Scale"); Text("1:1").bold().id("E1"); Callout(1)
    Spacer()
    HStack(spacing: 8) { Label("Paper"); ComboBox(items: ["Letter, tiled", "Tabloid, tiled"], currentText: "Letter, tiled").frame(width: 150); Text("2 pages") }.id("E2"); Callout(2)
    Spacer()
  }
  HStack(alignment: .top, spacing: 16) {
    VStack(alignment: .leading, spacing: 8) {
      HStack(spacing: 8) { Text("Page preview").bold(); Callout(4) }
      Image("DLG-WOOD-02/preview.svg").frame(width: 640, height: 268).border(.separator).id("E4")
    }
    VStack(alignment: .leading, spacing: 8) {
      HStack(spacing: 8) { Text("Stations").bold(); Callout(3) }
      TableWidget(columns: ["Station", "From the top, in", "Diameter, in"],
                  rows: [["1", "5 1/2", "Ø2"], ["2", "6 1/2", "Ø1 1/2"], ["3", "7 1/2", "Ø1 7/8"], ["4", "17", "Ø1 1/8"], ["5", "18 1/4", "Ø1 3/8"]])
        .id("E3")
    }
    .frame(width: 270)
  }
  HBoxLayout(spacing: 8) { Spacer(); HStack(spacing: 8) { PushButton("Save PDF"); PushButton("Print", default: true) }.id("E5"); Callout(5) }
}
.padding(16).frame(width: 960)
```

**States.**

- state reminder: after Print → "In the print window choose Actual size, not Fit to page. Then measure the 1 in square." with "Continue" and "Cancel"; in a project in millimetres "25 mm square"
- state too wide: the part does not fit across the paper → "This part is too wide for Letter paper. Choose Tabloid", and Print and Save PDF are off

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Scale | — | fixed at "1:1" |
| Paper | — | "Letter, tiled", "Tabloid, tiled"; the line "2 pages" |
| Station table | the profile | number, distance from the top and diameter of each station; "Station", "From the top, in", "Diameter, in" |
| Page preview | — | pages with overlap marks and the check square |
| Print and Save PDF | — | buttons |

</div>

**Entry and exit.**

- entry: select the turned part ▸ "Drawing" ▸ "Turning template", which is in the toolbar while there is a turned part; with one turned part nothing has to be selected
- Continue → opens the system's print window

### DLG-WOOD-03 Plan set { #dlg-wood-03 }

**Kind:** — · **Use cases:** [UC-WOOD-05](#uc-wood-05) · **Status:** draft

**Purpose.** One click makes the paper for the shop; ticks take away what is not needed.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/wood"
@Screen(title: "Plan set", id: "DLG-WOOD-03", device: .fit, chrome: "windows", window: "dialog")

// A page of the plan set, small.
struct Thumb: View {
  var picture: String
  var name: String
  var body: some View {
    VStack(spacing: 3) { Image(picture).frame(width: 120, height: 92); Text(name).font(.caption) }.frame(width: 124)
  }
}

// A sheet with its tick and its number of pages.
struct SheetTick: View {
  var name: String
  var on: Bool = true
  var pages: String = "1 page"
  var body: some View {
    HStack { CheckBox(name, checked: on); Spacer(); Text(pages).foregroundStyle(.secondary) }
  }
}

VBoxLayout(spacing: 14) {
  HStack(alignment: .top, spacing: 18) {
    VStack(alignment: .leading, spacing: 10) {
      HStack(spacing: 8) { Text("Sheets").bold(); Callout(1) }
      VStack(alignment: .leading, spacing: 6) {
        SheetTick(name: "Overall"); SheetTick(name: "Exploded"); SheetTick(name: "Leg"); SheetTick(name: "Long apron"); SheetTick(name: "Short apron")
        SheetTick(name: "Joinery details"); SheetTick(name: "Cut list"); SheetTick(name: "Sheet layout", on: false)
      }
      .padding(8).frame(maxWidth: .infinity).background(.surface).border(.separator).id("E1")
      HStack(spacing: 8) { Text("1:1 templates").bold(); Callout(3) }
      SheetTick(name: "Leg", pages: "adds 2 pages").padding(8).background(.surface).border(.separator).id("E3")
      HStack(spacing: 8) { Text("Paper").bold().frame(width: 44); ComboBox(items: ["Letter", "Tabloid"], currentText: "Letter").frame(width: 110).id("E2"); Callout(2) }
    }
    .frame(width: 250)
    VStack(alignment: .leading, spacing: 10) {
      HStack(spacing: 8) { Text("Preview").bold(); Text("9 pages").foregroundStyle(.secondary); Callout(4) }
      VStack(alignment: .leading, spacing: 12) {
        HStack(spacing: 12) { Thumb(picture: "DLG-WOOD-03/overall.svg", name: "1 Overall"); Thumb(picture: "DLG-WOOD-03/exploded.svg", name: "2 Exploded"); Thumb(picture: "DLG-WOOD-03/leg.svg", name: "3 Leg") }
        HStack(spacing: 12) { Thumb(picture: "DLG-WOOD-03/apronl.svg", name: "4 Long apron"); Thumb(picture: "DLG-WOOD-03/aprons.svg", name: "5 Short apron"); Thumb(picture: "DLG-WOOD-03/joinery.svg", name: "6 Joinery details") }
        HStack(spacing: 12) { Thumb(picture: "DLG-WOOD-03/cutlist.svg", name: "7 Cut list"); Thumb(picture: "DLG-WOOD-03/t1.svg", name: "8 Leg 1:1"); Thumb(picture: "DLG-WOOD-03/t2.svg", name: "9 Leg 1:1") }
      }
      .padding(12).background(.surface).border(.separator).id("E4")
    }
  }
  HBoxLayout(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("Export PDF", default: true).id("E5"); Callout(5) }
}
.padding(16).frame(width: 740)
```

**States.**

- state nothing to plan: → "Make a part first"
- state places to look at: Test fit found something → amber "2 places don't fit" with "Look first", which closes the window and opens Test fit (SCR-WOOD-04); export is still allowed
- state parts left out: a step of a part has failed, or a drawn part is not placed in Assembly while others are → amber "Cannot be computed, no page and not in the cut list: ‹names›" or "Not placed in Assembly, no page and not in the cut list: ‹names›"; the other sheets can be exported

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Sheets | — | tick list: "Overall", "Exploded", one per part that is cut, "Joinery details" when there are joints, "Cut list", and "Sheet layout" when there are sheet parts, each with its number of pages; ticked ones are made; equal parts share one sheet |
| Paper | — | "Letter" or "Tabloid" |
| 1:1 templates | curved parts | tick per part, "adds 2 pages"; ticked at first; there only when a part has a curved edge |
| Preview | — | thumbnails in order, each with the number and the name of its sheet, and the number of pages beside "Preview", such as "9 pages" |
| Export PDF | — | default button; asks where to save, and is grey with "Tick a sheet first" while nothing is ticked |

</div>

**Entry and exit.**

- entry: Drawing tab ▸ "Plan set", or "Print plans" in the toolbar
- drag a thumbnail, or Alt with an arrow key → changes the order of the sheets; the pages of one sheet stay together
- the last choices are kept for the project when the file is written, as one step of Undo; Cancel keeps nothing

### SCR-WOOD-01 Lumber and sheet shelves, and the Stock list { #scr-wood-01 }

**Kind:** — · **Use cases:** [UC-WOOD-01](#uc-wood-01), [UC-WOOD-05](#uc-wood-05) · **Status:** draft

**Purpose.** Nominal names for finding, true sizes for modelling, always side by side.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/wood"
@Screen(title: "coffee table — HackCAD", id: "SCR-WOOD-01", device: .wide)

AppWindow(selected: "Walnut 4/4", hint: "Double-click a card to use its stock, or drag it into the view") tools: {
  WoodTools()
} left: {
  Label("Model tree")
  TabWidget(selection: "Parts") {
    Tab("Parts") {
      TreeWidget {
        TreeWidgetItem("Leg × 4") { WoodChip(process: "cut") }
        TreeWidgetItem("Aprons × 4") { WoodChip(process: "cut") }
      }
    }
    Tab("Sketches") { Label("") }
  }
  .frame(maxHeight: .infinity)
  HBoxLayout(spacing: 8) { Label("Library"); Spacer(); Callout(1) }
  VStack(alignment: .leading, spacing: 6) {
    Text("▾ Lumber").bold()
    StockCard(picture: "SCR-WOOD-01/walnut.svg", name: "Walnut 4/4", size: "actual 1 in · 6 × 96", selected: true)
    HStack(spacing: 6) { PushButton("Use this stock", default: true).id("E2"); Callout(2); Spacer() }
    StockCard(picture: "SCR-WOOD-01/maple.svg", name: "Maple 12/4", size: "actual 3 in · 6 × 96")
    HStack { PushButton("Use this stock"); Spacer() }
    Text("▸ Sheet goods").bold()
    Text("▸ Hardware").bold()
  }
  .padding(6).frame(maxWidth: .infinity).border(.separator).id("E1")
} viewport: {
  ZStack(alignment: .topLeading) {
    Viewport(picture: "SCR-WOOD-01/viewport.svg", cube: "shared/cube-iso.svg")
    VStack { Floating(width: 560) {
      HStack(spacing: 8) { Text("▾ Stock"); Callout(5) }
      TableWidget(columns: ["Name", "Rough", "Milled", "Parts", ""],
                  rows: [["Walnut 4/4", "1 in", "3/4 in", "8", "at the origin, ✓ project stock"],
                         ["Maple 12/4", "3 in", "2 1/4 in square", "4", ""]], selection: [0])
      HStack { PushButton("Take the board away"); Spacer() }
    } }
    .padding(.leading, 8).padding(.top, 8).id("E5")
  }
} right: {
  Label("Properties")
  VBoxLayout(spacing: 10) {
    Text("Walnut 4/4").font(.headline)
    VStack(alignment: .leading, spacing: 4) {
      Text("actual 1 in · 6 × 96")
      Text("Sold as 4/4, really 1 in")
      Text("Has grain, along its length")
      HStack(spacing: 8) { Text("Sizes from:"); Link("NHLA rules, Standard Thicknesses", destination: "#"); Callout(8) }
      Text("Boards come in random widths: measure your board")
    }
    .id("E8")
    HStack(spacing: 6) { PushButton("Use this stock"); Spacer() }
    HStack(spacing: 8) { PushButton("Set as project stock").disabled().id("E3"); Callout(3); Spacer() }
    Separator()
    HStack(spacing: 8) { Text("Mill to").bold(); Callout(4) }
    VStack(alignment: .leading, spacing: 6) {
      RadioButton("Leave it rough")
      RadioButton("Thickness", checked: true)
      RadioButton("Square")
      LineEdit("3/4", placeholderText: "size or parameter").frame(maxWidth: .infinity).state(.focused)
    }
    .id("E4")
    Separator()
    HStack(spacing: 8) { Text("Edit sizes").bold(); Callout(6) }
    VStack(alignment: .leading, spacing: 6) {
      FormLayout {
        FormRow("Actual thickness:") { LineEdit("1 in") }
        FormRow("Width:") { LineEdit("6 in") }
        FormRow("Length:") { LineEdit("96 in") }
        FormRow("Keep in:") { ComboBox(items: ["This project only", "My library", "Everyone in the space"], currentText: "This project only") }
      }
      HStack(spacing: 6) { PushButton("Save sizes"); PushButton("Reset to library").disabled(); Spacer() }
    }
    .id("E6")
    Separator()
    VStack(alignment: .leading, spacing: 6) {
      HStack(spacing: 8) { LineEdit(placeholderText: "Name of a new stock").frame(maxWidth: .infinity); Callout(7) }
      HStack { PushButton("Add as new stock").disabled(); Spacer() }
    }
    .id("E7")
    Spacer()
  }
  .padding(6).frame(maxHeight: .infinity)
} history: {
  Step(label: "Parameters"); Step(label: "Stock: walnut", state: "active"); RollbackBar()
}
```

**States.**

- state empty list: → "No stock yet · Pick a board or sheet and click Use this stock"
- state edited: an actual size differs from the library → "edited · library says 23/32 in" under the fields
- state error: a size is 0 or milled size is larger than rough → red field or line, "A board can't be milled thicker than it is"
- state not used: the project does not use the rough board shown → Mill to is off, "Use this stock first: the milled size belongs to the project"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Stock cards | shelves "Lumber" and "Sheet goods" of the library, and its search | name, true size underneath ("Plywood, 3/4 in (birch)" over "actual 0.71 in · 48 × 96"), picture in the colour of the wood |
| Use this stock | on every card and in the panel | makes it the stock of the selected parts, or of the parts drawn next; in an empty project the board also lies at the origin |
| Set as project stock | card menu and panel | new wood bodies start with it; off for the stock that is it already |
| Mill to | panel of rough lumber | "Leave it rough", "Thickness" with "3/4", or "Square" with a size or parameter |
| Stock list | card "Stock" in the upper left corner of the view | the project's stocks: rough and milled size, number of parts, the marks "✓ project stock", "parts drawn next" and "at the origin"; a click on a row opens its panel, the heading folds the list, "Take the board away" removes the one at the origin |
| Edit sizes | panel | fields "Actual thickness", "Width" and "Length", "Keep in" with "This project only", "My library" and "Everyone in the space", "Save sizes" (or Enter in a field), and "Reset to library", which reads "Remove" for a stock that was added by hand |
| New stock | panel, under the sizes | a name and "Add as new stock": like the stock shown, with the sizes in the fields, in the library that "Keep in" names, else in "My library" |
| About the stock | top of the panel | true size, what it is sold as, whether it has grain, where the sizes come from (with a link to the standard) and what to know before relying on them |

</div>

**Entry and exit.**

- double-click a card, or Enter on it → same as E2
- drag a card into the view → places a sheet or board at the origin, for the parts drawn next
- hover an actual size → the line "Sold as 3/4 in, really 23/32 in"
- Esc, or selecting something in the model → the panel of the stock closes
- click a card, a row of E5 or "From" in SCR-PARAM-01.E6 → opens the panel of that stock

### SCR-WOOD-02 Cut from stock { #scr-wood-02 }

**Kind:** — · **Use cases:** [UC-WOOD-01](#uc-wood-01) · **Status:** draft

**Purpose.**

Cutting a part should feel like marking out a sheet: two sizes and which way the grain runs.

**As built (#75).** The step card counts three steps; once the rectangle is drawn, "3 Name the part" is the current one. The stock is named with its real thickness, as on its card. Dashed lines beside the rectangle show the wood the saw takes. Under the saw cut a line says whether parts keep their grain direction on the sheet. The part appears in the tree and the history when it is made, not while it is drawn.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/wood"
@Screen(title: "router table top — HackCAD", id: "SCR-WOOD-02", device: .wide)

AppWindow(selected: "Sheet: Plywood, 3/4 in (birch)", hint: "Drag a rectangle on the sheet, then type the two sizes · Tab moves between them") tools: {
  WoodTools(active: "Cut from stock")
} left: {
  Label("Model tree")
  TabWidget(selection: "Parts") {
    Tab("Parts") {
      Label("No parts yet")
    }
    Tab("Sketches") { Label("") }
  }
  .frame(maxHeight: .infinity)
  LibraryShelves()
} viewport: {
  ZStack(alignment: .topLeading) {
    Viewport(picture: "SCR-WOOD-02/viewport.svg", cube: "shared/cube-top.svg").id("E2")
    HStack(spacing: 8) {
      VStack(spacing: 6) {
        HStack(spacing: 6) { Label("Length").frame(width: 48); LineEdit("20 in").frame(width: 80).state(.focused) }
        HStack(spacing: 6) { Label("Width").frame(width: 48); LineEdit("14 in").frame(width: 80) }
      }
      .padding(8).background(.background).border(.blue).cornerRadius(4).id("E1")
      Callout(1)
    }
    .padding(.leading, 250).padding(.top, 186)
  }
} right: {
  Label("Properties")
  VBoxLayout(spacing: 12) {
    StepCard(title: "Cut from stock", done: ["1 Pick the stock", "2 Draw the outline"], now: "3 Name the part", next: [])
    VStack(alignment: .leading, spacing: 4) {
      Text("Plywood, 3/4 in (birch)").bold()
      Text("0.71 in thick").foregroundStyle(.secondary)
    }
    HStack(spacing: 8) { Text("Grain").bold(); Callout(3) }
    VStack(alignment: .leading, spacing: 6) {
      RadioButton("along the 20 in side", checked: true)
      RadioButton("along the 14 in side")
    }
    .id("E3")
    HStack(spacing: 8) { Text("Name").bold(); LineEdit("Part 1").id("E4"); Callout(4) }
    Separator()
    HStack(spacing: 8) { Text("Saw cut").bold(); Callout(5) }
    VStack(alignment: .leading, spacing: 4) {
      Text("1/8 in · from Table saw")
      Text("The saw turns this much wood into dust at each cut").foregroundStyle(.secondary)
      Text("Parts keep their grain direction on the sheet").foregroundStyle(.secondary)
    }
    .id("E5")
    Spacer()
    HBoxLayout(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("OK", default: true) }
  }
  .padding(6).frame(maxHeight: .infinity)
} history: {
  RollbackBar()
}
```

**States.**

- state no stock: → the tool asks in the hint bar, "Pick a stock first", and opens the shelf
- state too big: the rectangle leaves the stock → red outline and the side that is exceeded, "Longer than the sheet (96 in)" or "Wider than the sheet (48 in)"; a stock without grain may take the part either way until a direction is picked
- state made: the finished part is selected → its arrow stays on it, and Properties names its stock, its finished size and its grain
- state no grain: the stock is MDF or another material without grain → E3 reads "MDF has no grain" and still allows a direction

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Size fields | — | "Length" and "Width" beside the rectangle, or "Length" only on a board; Tab moves between them |
| Grain arrow | the part being drawn | on the rectangle, with wood-grain lines |
| Grain choice | — | "along the 20 in side" and "along the 14 in side"; the numbers follow the rectangle |
| Name | — | "Part 1" until typed over |
| Saw cut | saw profile | "1/8 in · from Table saw", with the line "The saw turns this much wood into dust at each cut" |

</div>

**Entry and exit.**

- entry: "Cut from stock" in the toolbar, or in search
- drag on the sheet from a corner → the rectangle; on a board, drag along it; sizes typed without a drag → the rectangle starts at the sheet's corner
- Enter or OK → the part is made, with a cut chip; Esc → nothing is made
- the step is opened again in the history → the same panel with its sizes and grain, on the saw it was cut with

### SCR-WOOD-03 Joinery { #scr-wood-03 }

**Kind:** — · **Use cases:** [UC-WOOD-01](#uc-wood-01) · **Status:** draft

**Purpose.**

One tool for six joints. Both parts change in the preview, because that is the thing to understand.

**As built (#76).** The panel works like those of the other tools: its heading, its fields and "OK" are where they are elsewhere, and the "Joinery" button stands with the model's tools. The view does not pull the parts apart: they are drawn where they are, and the parts of the joint that the wood hides are drawn over them. The result line (E5) appears after OK, when the panel has closed; the mockup shows it below the panel only to give it a place. 

**As built (#78).** The state S3 shows only what the last joint left open: a place that was there when the project was opened is not announced, it stands in the list of Test fit (SCR-WOOD-04). The message goes when the joint fits, and can be closed. In a window so narrow that the properties are folded away, the message waits there, and only the outline with its size stands in the view.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/wood"
@Screen(title: "coffee table — HackCAD", id: "SCR-WOOD-03", device: .wide)

AppWindow(selected: "2 parts selected", hint: "Pick another joint or type the sizes · Enter makes the joint") tools: {
  WoodTools(active: "Joinery")
} left: {
  Label("Model tree")
  TabWidget(selection: "Parts") {
    Tab("Parts") {
      TreeWidget {
        TreeWidgetItem("Leg 1") { WoodChip(process: "cut", on: true) }.selected()
        TreeWidgetItem("Leg 2") { WoodChip(process: "cut") }
        TreeWidgetItem("Apron, front") { WoodChip(process: "cut", on: true) }.selected()
        TreeWidgetItem("Apron, back") { WoodChip(process: "cut") }
      }
    }
    Tab("Sketches") { Label("") }
  }
  .frame(maxHeight: .infinity)
  LibraryShelves()
} viewport: {
  Viewport(picture: "SCR-WOOD-03/viewport.svg", cube: "shared/cube-iso.svg")
} right: {
  Label("Properties")
  VBoxLayout(spacing: 8) {
    HStack(spacing: 8) { Text("Joint type").bold(); Callout(1) }
    VStack(alignment: .leading, spacing: 5) {
      HStack(alignment: .top, spacing: 6) { PictureChoice(picture: "SCR-WOOD-03/dado.svg", name: "Dado", width: 122, height: 60); PictureChoice(picture: "SCR-WOOD-03/rabbet.svg", name: "Rabbet", width: 122, height: 60) }
      HStack(alignment: .top, spacing: 6) { PictureChoice(picture: "SCR-WOOD-03/mortise.svg", name: "Mortise and tenon", width: 122, height: 60, selected: true); PictureChoice(picture: "SCR-WOOD-03/dowel.svg", name: "Dowel", width: 122, height: 60) }
      HStack(alignment: .top, spacing: 6) { PictureChoice(picture: "SCR-WOOD-03/pocket.svg", name: "Pocket hole", width: 122, height: 60); PictureChoice(picture: "SCR-WOOD-03/box.svg", name: "Box joint", width: 122, height: 60) }
    }
    .id("E1")
    HStack(spacing: 8) { Text("Parts").bold(); Callout(2) }
    VStack(alignment: .leading, spacing: 6) { Text("Leg 1 gets the mortise · Apron, front goes in"); HStack(spacing: 8) { PushButton("Swap").disabled(); Text("×") } }.id("E2")
    HStack(spacing: 8) { Text("Sizes").bold(); Callout(3) }
    FormLayout {
      FormRow("Tenon thickness") { LineEdit("1/4 in").state(.focused) }
      FormRow("Length") { LineEdit("1 in") }
      FormRow("Shoulders all round") { LineEdit("1/4 in") }
      FormRow("Gap for glue") { LineEdit("0 in") }
    }
    .id("E3")
    HStack(spacing: 8) { CheckBox("Apply to all 8 places like this", checked: true).id("E4"); Callout(4) }
    HStack(spacing: 8) { Text("✓ 8 joints · 4 parts got longer").foregroundStyle(.green).id("E5"); Callout(5) }
    Spacer()
    HBoxLayout(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("OK", default: true) }
  }
  .padding(6).frame(maxHeight: .infinity)
} history: {
  Step(label: "Leg blank"); Step(label: "Revolve leg"); Step(label: "Pattern"); Step(label: "Aprons"); Step(label: "Joinery · preview", state: "active"); RollbackBar()
}
```

**States.**

- state needs parts: fewer than two parts selected → "Pick two parts that meet"
- state cannot join: the parts do not meet → both are outlined in amber and the panel says how far apart they are, "The parts don't meet: they are 3/4 in apart"; a type does not suit them → it is grey with the reason, "A box joint needs two parts that meet at a corner"
- state gap or overlap after the joint → outline in the view, amber for a gap, red and hatched for an overlap, and in the properties "The joint does not fit" with the largest place, its size and "Fix fit"; further places are counted, "2 more places: open Test fit"
- state refused: the joint would leave too little wood, or the two parts are joined already → the panel says why, and "OK" is grey

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Joint type | — | picture list: "Dado", "Rabbet", "Mortise and tenon", "Dowel", "Pocket hole", "Box joint" |
| Parts | the selection | "Side gets the groove · Shelf goes in", with the button "Swap", which is grey with the reason where the parts cannot be exchanged, and a cross to pick other parts |
| Sizes | defaults from the parts' thickness | the fields of the chosen type, such as "Tenon thickness" 1/4 in, "Length" 1 in, "Shoulders all round" 1/4 in and "Gap for glue"; the main sizes also stand beside the joint in the view |
| Apply to all | similar pairs found | "Apply to all 8 places like this" |
| Result line | after OK, until the next action | "✓ 8 joints · 4 parts got longer" in the properties, or at the bottom of the view when those are folded away; the parts are highlighted, each with its note, such as "+1 in tenon, 2 ends" |

</div>

**Entry and exit.**

- entry: select two or more parts ▸ "Joinery"
- choose a type → the ghost of both parts changes at once
- "Swap" → the groove moves to the other part
- Enter, in the panel or in the view, commits both parts in one step; one Undo removes the joint, or all that were made together
- Fix fit → the part in the joint is resized until it fits, in one undoable step; when a parameter sets its length the panel says which, and nothing changes

### SCR-WOOD-04 Test fit and build order { #scr-wood-04 }

**Kind:** — · **Use cases:** [UC-WOOD-01](#uc-wood-01) · **Status:** draft

**Purpose.**

Report on one side, rehearsal on the other: both answer "will it go together?"

> **As built (#78).** The tool is on the panel of the properties like every other tool, so its heading "Test fit" stands under "Properties". The places take room only while there are any. The outlines carry their size in the view, with a sign beside the word, so that a gap and an overlap can be told apart without colour. The first part takes its second of the play too. There is no button that brings back the proposed order; Undo does.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/wood"
@Screen(title: "bookshelf — HackCAD", id: "SCR-WOOD-04", device: .wide)

AppWindow(selected: "Nothing selected", hint: "Space plays or pauses the build order · left and right arrows step · Esc closes") tools: {
  WoodTools(active: "Test fit")
} left: {
  Label("Model tree")
  TabWidget(selection: "Parts") {
    Tab("Parts") {
      TreeWidget {
        TreeWidgetItem("Left side") { WoodChip(process: "cut") }
        TreeWidgetItem("Right side") { WoodChip(process: "cut") }
        TreeWidgetItem("Top") { WoodChip(process: "cut") }
        TreeWidgetItem("Shelf 1") { WoodChip(process: "cut") }
        TreeWidgetItem("Shelf 2") { WoodChip(process: "cut") }
        TreeWidgetItem("Bottom") { WoodChip(process: "cut") }
        TreeWidgetItem("Back panel") { WoodChip(process: "cut") }
      }
    }
    Tab("Sketches") { Label("") }
  }
  .frame(maxHeight: .infinity)
  LibraryShelves()
} viewport: {
  Viewport(picture: "SCR-WOOD-04/viewport.svg")
} right: {
  Label("Properties")
  VBoxLayout(spacing: 10) {
    Text("Test fit").font(.headline)
    HStack(spacing: 8) { Text("⚠ 2 places to look at").font(.headline).foregroundStyle(.orange).id("E1"); Callout(1) }
    HStack(spacing: 8) { Text("Places").bold(); Callout(2) }
    VStack(alignment: .leading, spacing: 8) {
      VStack(alignment: .leading, spacing: 5) {
        Text("Gap 1/16 in · Shelf 2 in Left side")
        HStack(spacing: 6) { PushButton("Fix fit"); PushButton("Show"); Spacer() }
      }
      .padding(8).frame(maxWidth: .infinity).background(.surface).border(.orange).cornerRadius(3)
      VStack(alignment: .leading, spacing: 5) {
        Text("Overlap 1/32 in · Shelf 1 in Right side")
        HStack(spacing: 6) { PushButton("Fix fit"); PushButton("Show"); Spacer() }
      }
      .padding(8).frame(maxWidth: .infinity).background(.surface).border(.red).cornerRadius(3)
    }
    .id("E2")
    Separator()
    HStack(spacing: 8) { Text("Build order").font(.headline); Callout(3) }
    ListWidget {
      ListWidgetItem("≡  1  Left side"); ListWidgetItem("≡  2  Bottom"); ListWidgetItem("≡  3  Shelf 2"); ListWidgetItem("≡  4  Shelf 1")
      ListWidgetItem("≡  5  Top"); ListWidgetItem("≡  6  Right side"); ListWidgetItem("≡  7  Back panel")
    }
    .id("E3")
    HStack(spacing: 8) { Text("Explode").bold(); Callout(4) }
    VStack(alignment: .leading, spacing: 4) {
      Slider(value: 0, maximum: 100)
      HStack { Text("together").font(.caption); Spacer(); Text("apart").font(.caption) }
      PushButton("▶ Play")
    }
    .id("E4")
    Spacer()
    HStack(spacing: 8) { PushButton("Print order").id("E5"); Callout(5); Spacer() }
  }
  .padding(6).frame(maxHeight: .infinity)
} history: {
  Step(label: "Stock: plywood"); Step(label: "Sides"); Step(label: "Shelves"); Step(label: "Dado 1"); Step(label: "Dado 2"); RollbackBar()
}
```

**States.**

- state nothing to check: no joints → "Join two parts to test the fit", without places and without a build order
- state found: → each place is outlined in amber (gap) or red and hatched (overlap) in the view
- state playing: the part of the current step moves in along its joint; the list marks the step

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Result line | last check | "✓ All joints fit" in green, or "⚠ 2 places to look at"; "Testing the fit …" while it runs |
| Places list | gaps and overlaps, largest first | "Gap 1/16 in · Shelf 2 in Left side", with "Fix fit" and "Show", in a frame that is amber for a gap and red and hatched for an overlap |
| Build order | steps | numbered list of parts; drag to reorder, or Alt with the up and down arrows; a part that cannot go in at its step has a warning that names the parts in the way |
| Explode slider | — | from together to apart; "▶ Play" steps through the order, one second a part, and turns into "❚❚ Pause" |
| Print order | — | opens the plans (DLG-WOOD-03) with the exploded sheet ticked, where the parts have the numbers of this order; grey with "Join two parts first" without joints |

</div>

**Entry and exit.**

- entry: "Test fit" in the toolbar; it also runs by itself after each change of a project that has joints
- click a place or its "Show" → the parts come together and the view zooms to it; closing the tool brings back the view as it was
- Space → plays or pauses; left and right arrows step, also while the slider has the keyboard

### SCR-WOOD-05 Panel from boards { #scr-wood-05 }

**Kind:** — · **Use cases:** [UC-WOOD-02](#uc-wood-02) · **Status:** draft

**Purpose.** Shows the one thing beginners do not know about wide tops, at the moment they make one.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/wood"
@Screen(title: "coffee table — HackCAD", id: "SCR-WOOD-05", device: .wide)

AppWindow(selected: "1 body", hint: "Drag a joint between two boards to change their widths") tools: {
  WoodTools(active: "Panel from boards")
} left: {
  Label("Model tree")
  TabWidget(selection: "Parts") {
    Tab("Parts") {
      TreeWidget {
        TreeWidgetItem("Leg × 4") { WoodChip(process: "cut") }
        TreeWidgetItem("Aprons × 4") { WoodChip(process: "cut") }
        TreeWidgetItem("Top") { WoodChip(process: "cut", on: true) }.selected()
      }
    }
    Tab("Sketches") { Label("") }
  }
  .frame(maxHeight: .infinity)
  LibraryShelves()
} viewport: {
  Viewport(picture: "SCR-WOOD-05/viewport.svg", cube: "shared/cube-iso.svg")
} right: {
  Label("Properties")
  VBoxLayout(spacing: 10) {
    HStack(spacing: 8) { Text("Panel from boards").font(.headline); Callout(1) }
    FormLayout {
      FormRow("Length:") { LineEdit("44 in").state(.focused) }
      FormRow("Width:") { LineEdit("22 in") }
      FormRow("Made from") { Label("Walnut 4/4") }
    }
    .id("E1")
    Separator()
    HStack(spacing: 8) { Text("Board width").bold(); Callout(2) }
    VStack(alignment: .leading, spacing: 4) {
      LineEdit("5 1/2 in")
      Text("4 boards, 5 1/2 in each").foregroundStyle(.secondary)
    }
    .id("E2")
    Separator()
    HStack(spacing: 8) { Text("Board ends").bold(); Callout(3) }
    VStack(alignment: .leading, spacing: 4) {
      Image("SCR-WOOD-05/endgrain.svg").frame(width: 244, height: 72)
      Text("Alternating rings keep the top flatter").foregroundStyle(.secondary)
    }
    .id("E3")
    Spacer()
    HBoxLayout(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("OK", default: true) }
  }
  .padding(6).frame(maxHeight: .infinity)
} history: {
  Step(label: "Aprons"); Step(label: "Joinery"); Step(label: "Top · preview", state: "active"); RollbackBar()
}
```

**States.**

- state one board: the panel is no wider than a board → "One board is wide enough"
- state no lumber stock: → "Pick a lumber stock first" with a button to the shelf

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Size and stock | — | "Length", "Width", and the line "Made from 1 × 8" with the lumber stock that is used |
| Board width | — | the widest a board may get, 5 1/2 in at first; the line under it says "4 boards, 5 1/2 in each" |
| End-grain picture | the boards | board ends with rings curving up and down in turn, "up" and "down" under them, and the line "Alternating rings keep the top flatter" |

</div>

**Entry and exit.**

- entry: "Panel from boards" in the toolbar
- drag a joint between two boards → changes their widths, no board under 1 in

### SCR-WOOD-06 Turning profile { #scr-wood-06 }

**Kind:** — · **Use cases:** [UC-WOOD-03](#uc-wood-03) · **Status:** draft

**Purpose.** A sketch with a lathe's habits: an axis, diameters and stations. As built (#79) it is the usual sketch with a section Turning profile in Properties, and the first hint says how to begin, with Alt for a slight taper.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/wood"
@Screen(title: "coffee table — HackCAD", id: "SCR-WOOD-06", device: .wide)

AppWindow(selected: "Fully defined", hint: "D, then a point of the outline, sets a diameter and its station") tools: {
  ForEach(["Line", "Rectangle", "Circle", "Arc", "Spline", "Project", "Offset", "Trim", "Mirror", "Construction"]) { t in ToolButton(t) }
  Separator()
  ToolButton("Dimension"); ToolButton("Constrain ▾")
  Separator()
  ToolButton("Turning profile", checked: true)
  Spacer()
  PushButton("✓ Finish sketch").border(.green)
} left: {
  Label("Model tree")
  TabWidget(selection: "Parts") {
    Tab("Parts") {
      TreeWidget {
        TreeWidgetItem("Leg", expanded: true) {
          WoodChip(process: "cut")
          TreeWidgetItem("Turning profile").selected()
        }
      }
    }
    Tab("Sketches") { Label("") }
  }
  .frame(maxHeight: .infinity)
  LibraryShelves()
} viewport: {
  ZStack { ZStack { Viewport(picture: "SCR-WOOD-06/viewport.svg").id("E1") }.frame(maxWidth: .infinity, maxHeight: .infinity).id("E2") }.frame(maxWidth: .infinity, maxHeight: .infinity).id("E3")
} right: {
  Label("Properties")
  VBoxLayout(spacing: 12) {
    Text("Turning profile").font(.headline)
    HStack(spacing: 8) { Text("Keep square above").bold(); Callout(4) }
    LineEdit("5").state(.focused).id("E4")
    Text("empty means round all over").foregroundStyle(.secondary)
    Separator()
    HStack(spacing: 8) { PushButton("Revolve leg", default: true).id("E5"); Callout(5); Spacer() }
    Spacer()
  }
  .padding(6).frame(maxHeight: .infinity)
} history: {
  Step(label: "Stock: maple"); Step(label: "Leg blank"); Step(label: "Sketch: turning profile", state: "active"); RollbackBar()
}
```

**States.**

- state open outline: → "Close the outline at the centre line" with the gap marked
- state too thick: a diameter is larger than the blank → red dimension and "The blank is 2 1/4 in"
- state crosses the axis: → the crossing part is red, "Stay on one side of the centre line"
- state no way to turn it: the outline begins below the square top, the square top is as long as the blank, or a curve is no line or arc → the sentence that says what to change, such as "The outline starts 5 in from the top. Draw it up to 4 in, or keep the blank square down to 5 in"; all sentences of S1 to S4 that hold stand above Revolve leg, which is off

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Centre line | the blank's axis | dash-dot line; the sketch stays on one side of it |
| Mirrored ghost | the drawn half | the other half, faint and dashed |
| Diameter dimensions | stations | "Ø1 1/2" to the outline, and the distance from the top |
| Keep square above | — | a station, such as "5"; empty means round all over |
| Revolve leg | — | button |

</div>

**Entry and exit.**

- entry: click a face of the blank ▸ "Sketch" ▸ "Turning profile", or the tool "Turning profile" in the woodworking toolbar, which asks for a long side of a square blank; opening the step of a turned part opens the sketch again
- D, then a point of the outline → a diameter, and then the field for its station, which Esc leaves out
- Revolve leg → commits and returns to 3D; for a part that is turned already only the field changes it, at once

### SCR-WOOD-07 Inlay { #scr-wood-07 }

**Kind:** — · **Use cases:** [UC-WOOD-04](#uc-wood-04) · **Status:** draft

**Purpose.**

Plain words for the fit, and a picture for the radius (UF-52).

As built (#80) the number of a fit stands behind its word, and four rows were added that the first design lacked: where the shape comes from, what is picked, a gap of one's own and the bit. They stay below the rows that most members need. The library has no thin maple yet; a member who wants it adds it as a stock first.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/wood"
@Screen(title: "coffee table — HackCAD", id: "SCR-WOOD-07", device: .wide)

AppWindow(selected: "Compass rose, 6 in across", hint: "OK makes the pocket and the insert in one step") tools: {
  WoodTools(active: "Inlay")
} left: {
  Label("Model tree")
  TabWidget(selection: "Parts") {
    Tab("Parts") {
      TreeWidget {
        TreeWidgetItem("Leg × 4") { WoodChip(process: "cut") }
        TreeWidgetItem("Aprons × 4") { WoodChip(process: "cut") }
        TreeWidgetItem("Top", expanded: true) {
          WoodChip(process: "cut")
          TreeWidgetItem("Sketch: compass rose").selected()
        }
      }
    }
    Tab("Sketches") { Label("") }
  }
  .frame(maxHeight: .infinity)
  LibraryShelves()
} viewport: {
  VStack { Viewport(picture: "SCR-WOOD-07/viewport.svg", cube: "shared/cube-iso.svg") }.id("E5")
} right: {
  Label("Properties")
  VBoxLayout(spacing: 10) {
    Text("Inlay").font(.headline)
    HStack(spacing: 8) { Text("Shape").frame(width: 92); ComboBox(items: ["Shape of a sketch", "Drawing file"], currentText: "Shape of a sketch").id("E6"); Callout(6) }
    HStack(spacing: 8) { Text("Picked").frame(width: 92); Text("Compass rose").id("E7"); Callout(7) }
    HStack(spacing: 8) { Text("Pocket depth").frame(width: 92); LineEdit("1/8 in").state(.focused).id("E1"); Callout(1) }
    HStack(spacing: 8) { Text("Insert stock").frame(width: 92); ComboBox(items: ["Maple 1/8 in"], currentText: "Maple 1/8 in").id("E2"); Callout(2) }
    Separator()
    HStack(spacing: 8) { Text("Fit").bold(); Callout(3) }
    VStack(alignment: .leading, spacing: 6) {
      RadioButton("Tight (glue-in) · 0.002 in")
      RadioButton("Standard · 0.005 in", checked: true)
      RadioButton("Loose · 0.010 in")
    }
    .id("E3")
    HStack(spacing: 8) { Text("Per side").frame(width: 92); LineEdit("0.005 in").id("E8"); Callout(8) }
    Separator()
    HStack(spacing: 8) { Text("Minimum inside radius").bold(); Callout(4) }
    VStack(alignment: .leading, spacing: 8) {
      LineEdit("1/16 in").state(.hover)
      Image("SCR-WOOD-07/bit.svg").frame(width: 226, height: 88).border(.separator).shadow(radius: 4)
    }
    .id("E4")
    HStack(spacing: 8) { Text("Smallest bit").frame(width: 92); ComboBox(items: ["As large as the shape lets it", "1/4 in", "1/8 in", "1/16 in"], currentText: "As large as the shape lets it").id("E9"); Callout(9) }
    Spacer()
    HBoxLayout(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("OK", default: true) }
  }
  .padding(6).frame(maxHeight: .infinity)
} history: {
  Step(label: "Joinery"); Step(label: "Top"); Step(label: "Sketch: compass rose"); Step(label: "Inlay · preview", state: "active"); RollbackBar()
}
```

**States.**

- state open shape: → "The shape is not closed" with the gap marked
- state too fine: a part of the shape is narrower than the smallest bit → the edges it leaves are amber, "A 1/8 in bit can't reach here."; OK stays on
- state no stock: none is as thick as the pocket is deep → the button "Add a stock…" below E2 opens the shelf Sheet goods

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Pocket depth | — | "1/8 in" |
| Insert stock | the stocks of the project and of the library that are at least as thick as the pocket | a list, such as "Maple 1/8 in" |
| Fit | — | "Tight (glue-in) · 0.002 in", "Standard · 0.005 in", "Loose · 0.010 in": the word with the number per side, in the unit of the project; the middle one is chosen at first |
| Minimum inside radius | the shape and the bits | a value such as "1/16 in", half of the bit; it is read only, and hover shows the bit and the corner it makes |
| Preview | — | the pocket in the face and the insert above it, with rings around the corners that become round; none while a finished step is changed |
| Shape | where the shape comes from | "Shape of a sketch" or "Drawing file"; a drawing file has the fields of SCR-MODEL-14.E3 and E9, and the position and angle of SCR-MODEL-14.E5 as numbers |
| Picked | the shape or the face that was clicked | its name; before a click the hint below the view asks for it |
| Per side | the gap, for a number of one's own | a value; empty means the number of the fit |
| Smallest bit | 1/4, 1/8 or 1/16 in | "As large as the shape lets it", or one of the bits |

</div>

**Entry and exit.**

- entry: the tool "Inlay" in the woodworking toolbar, then a click on a closed shape of a sketch, or an SVG or DXF file dropped on a flat face
- OK → makes both parts in one step; editing the step opens the same panel

### SCR-WOOD-08 Cut list, Lumber order and Sheet layout { #scr-wood-08 }

**Kind:** — · **Use cases:** [UC-WOOD-05](#uc-wood-05) · **Status:** draft

**Purpose.**

Three views of the same parts: what to cut, what to buy, where to cut it.

The panel lies below the view instead of in a window of its own, so that a member sees the part that belongs to a row while the list is open. The lists are read from the model each time, and count each part as often as it is placed in Assembly; only the waste, the kerf and the grain setting are kept in the project.

There is one waste for all rough lumber of a project. The grade is not a property of the stocks that HackCAD comes with, so a waste of its own for each stock would ask a newcomer the same question several times.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/wood"
@Screen(title: "bookshelf — HackCAD", id: "SCR-WOOD-08", device: .fit, chrome: "windows")

VStack(alignment: .leading, spacing: 0) {
  AppWindow(selected: "Rail × 2", hint: "Click a row to select its part in the view") tools: {
    WoodTools(active: "Cut list")
  } left: {
    Label("Model tree")
    TabWidget(selection: "Parts") {
      Tab("Parts") {
        TreeWidget {
          TreeWidgetItem("Side panel L") { WoodChip(process: "cut") }
          TreeWidgetItem("Side panel R") { WoodChip(process: "cut") }
          TreeWidgetItem("Top") { WoodChip(process: "cut") }
          TreeWidgetItem("Bottom") { WoodChip(process: "cut") }
          TreeWidgetItem("Shelf × 4") { WoodChip(process: "cut") }
          TreeWidgetItem("Back panel") { WoodChip(process: "cut") }
          TreeWidgetItem("Stile × 2") { WoodChip(process: "cut") }
          TreeWidgetItem("Rail × 2") { WoodChip(process: "cut", on: true) }.selected()
        }
      }
      Tab("Sketches") { Label("") }
    }
    .frame(maxHeight: .infinity)
    LibraryShelves()
  } viewport: {
    VStack(spacing: 0) {
      Image("SCR-WOOD-08/model.svg").resizable().frame(width: 904, height: 384)
      VStack(alignment: .leading, spacing: 8) {
        HStack(spacing: 8) {
          TabBar(items: ["Cut list", "Lumber order", "Sheet layout"], selection: "Cut list"); Callout(1)
          Spacer()
          Toggle("Rough sizes", isOn: false).id("E3"); Callout(3)
          Spacer()
          HStack(spacing: 6) { PushButton("Save CSV"); PushButton("Print") }.id("E8"); Callout(8); Text("✕")
        }
        Table {
          TableRow { Text("Part").bold(); Text("Qty").bold(); Text("Thickness").bold(); Text("Width").bold(); Text("Length").bold(); Text("Grain").bold(); HStack(spacing: 6) { Text("Notes").bold(); Callout(2) } }
          TableRow { Text("Plywood, 3/4 in (birch) · 1 sheet, 48 × 96 in").bold(); Text(""); Text(""); Text(""); Text(""); Text(""); Text("") }
          TableRow { Text("Side panel"); Text("2"); Text("23/32"); Text("11 1/4"); Text("60"); Text("along the 60 in side"); Text("") }
          TableRow { Text("Top, bottom"); Text("2"); Text("23/32"); Text("11 1/4"); Text("35"); Text("along the 35 in side"); Text("") }
          TableRow { Text("Shelf"); Text("4"); Text("23/32"); Text("11 1/4"); Text("35"); Text("along the 35 in side"); Text("") }
          TableRow { Text("Plywood, 1/4 in · 1 sheet, 48 × 96 in").bold(); Text(""); Text(""); Text(""); Text(""); Text(""); Text("") }
          TableRow { Text("Back panel"); Text("1"); Text("7/32"); Text("35 1/2"); Text("59 1/2"); Text("along the 59 1/2 in side"); Text("") }
          TableRow { Text("Maple 4/4 · 2 board feet").bold(); Text(""); Text(""); Text(""); Text(""); Text(""); Text("") }
          TableRow { Text("Stile"); Text("2"); Text("3/4"); Text("1 1/2"); Text("60"); Text("along the 60 in side"); Text("") }
          TableRow { Text("▸ Rail").bold(); Text("2").bold(); Text("3/4").bold(); Text("1 1/2").bold(); Text("35").bold(); Text("along the 35 in side").bold(); Text("+1 in tenon, 2 ends").bold().id("E2") }
        }
        .frame(maxWidth: .infinity).id("E1")
      }
      .padding(8).frame(width: 904, height: 298)
    }
  } right: {
    Label("Properties")
    VBoxLayout(spacing: 10) {
      Text("Rail").font(.headline)
      FormLayout {
        FormRow("Stock:") { ComboBox(items: ["Maple 4/4"], currentText: "Maple 4/4") }
        FormRow("Length:") { LineEdit("35 in") }
        FormRow("Width:") { LineEdit("1 1/2 in") }
      }
      Spacer()
    }
    .padding(6).frame(maxHeight: .infinity)
  } history: {
    Step(label: "Stock: plywood"); Step(label: "Sides"); Step(label: "Shelves"); Step(label: "Dado 1"); Step(label: "Face frame"); Step(label: "Joinery"); RollbackBar()
  }
  .frame(width: 1440, height: 868)
  Separator()
  HStack(alignment: .top, spacing: 16) {
    VStack(alignment: .leading, spacing: 10) {
      Text("The same panel with its second tab").foregroundStyle(.secondary)
      TabBar(items: ["Cut list", "Lumber order", "Sheet layout"], selection: "Lumber order")
      HStack(spacing: 8) { Text("Lumber order").font(.headline); Callout(4) }
      VStack(alignment: .leading, spacing: 10) {
        HStack(spacing: 8) { Label("Waste"); ComboBox(items: ["FAS · 20 %", "#1 common · 30 %"], currentText: "FAS · 20 %").frame(width: 170); Text("for rough lumber").foregroundStyle(.secondary) }
        TableWidget(columns: ["Stock", "To buy", "Parts"],
                    rows: [["Maple 4/4", "2 board feet", "4"], ["Plywood, 3/4 in (birch)", "1 sheet, 48 × 96 in", "8"], ["Plywood, 1/4 in", "1 sheet, 48 × 96 in", "1"]])
      }
      .id("E4")
    }
    .frame(width: 560)
    VStack(alignment: .leading, spacing: 10) {
      Text("The same panel with its third tab").foregroundStyle(.secondary)
      HStack(spacing: 10) {
        TabBar(items: ["Cut list", "Lumber order", "Sheet layout"], selection: "Sheet layout")
        Spacer()
        HStack(spacing: 8) { Label("Kerf"); LineEdit("1/8").frame(width: 70); CheckBox("Keep grain direction", checked: true) }.id("E6"); Callout(6)
        Spacer()
        PushButton("Optimise", default: true).id("E7"); Callout(7)
      }
      HStack(spacing: 8) { PushButton("◂"); Text("Plywood, 3/4 in (birch) · sheet 1 of 1 · 81 % used").bold(); PushButton("▸"); Callout(5) }
      Image("SCR-WOOD-08/sheet.svg").resizable().frame(width: 696, height: 354).id("E5")
      Text("1 · Side panel L · 60 × 11 1/4 · grain along it").foregroundStyle(.secondary)
      Text("2 · Side panel R · 60 × 11 1/4 · grain along it").foregroundStyle(.secondary)
      Text("3 · Top · 35 × 11 1/4 · grain along it").foregroundStyle(.secondary)
    }
    .frame(maxWidth: .infinity)
  }
  .padding(16)
}
.frame(width: 1440)
```

**States.**

- state empty: no cut parts → "No parts to cut yet · Cut a part from stock"
- state does not fit: a part is larger than its sheet → listed above the layout in red with its size
- state no stock: a body is marked cut but has no stock → amber row "Pick a stock" above these parts; a click on it selects them
- state out of date: a part, how often it is placed, the kerf or the grain setting changed after the layout was made → "Out of date: the parts or settings changed · Optimise" in amber above the old layout, which is drawn paler; it stays until Optimise or until the tab is opened again
- state working: → "Working out the layout…"; the other tabs and the view can be used meanwhile; stopped before the first layout is ready → "No layout yet · Click Optimise"
- state not in the list: parts with a stock that are made in another way, a part that cannot be computed, or a drawn part that is not placed in Assembly while others are → a line below the list, "Made another way, not listed: ‹names›", "Cannot be computed, not listed: ‹names›" or "Not placed in Assembly, not listed: ‹names›"; on the other two tabs "Not placed in Assembly, not counted: ‹names›"
- state no lumber: no part has a stock → "Nothing to buy yet · Give the parts a stock" in the order, and no part from a sheet → "No parts from sheets · Give a part a sheet stock" in the layout

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Cut list | parts with the cut process | grouped by stock, the largest part first, with what to buy of the stock in the heading of its group; "Part", "Qty", "Thickness", "Width", "Length", "Grain", "Notes" |
| Notes | joints | "+1 in tenon, 2 ends"; the length of the row has it already |
| Rough sizes | — | switch, on the first tab only; shows each part of a rough board with the extra for milling |
| Lumber order | — | per stock: board feet, sheets or pieces; "Waste" with "FAS · 20 %" or "#1 common · 30 %", or a number that the member types; it counts for all rough lumber of the project |
| Sheet layout | sheets | one sheet at a time, with labelled parts, grain lines, its measures, the first three cuts dashed and numbered, "81 % used" in the line above it; arrows go to the sheet before and the next one |
| Kerf and Grain | the widest saw the parts were cut with, else 1/8 in | "1/8" in the unit of the project; "Keep grain direction" on; each with a one-line explanation on hover |
| Optimise | — | recomputes the layout; while it works it reads Cancel and stops it |
| Save CSV, Print | — | buttons; Save CSV writes the cut list whichever tab is open, and Print takes the tab that is open; where the names of the tabs would lose their room, they stand in a row of their own below the tabs, with Rough sizes |

</div>

**Entry and exit.**

- entry: "Cut list" in the toolbar, then the tabs "Cut list", "Lumber order", "Sheet layout"
- click a row → selects the part in the view, and the reverse
- change a size in the model → the lists change at once
- the panel stands below the view and stays while other tools are used; its cross or a second click on the tool closes it
- hover → a row says its sizes with decimals, a line of rough lumber its board feet before rounding
- change the waste, the kerf or the grain setting → one undoable step, kept in the project
- Save CSV → asks where; then "Saved as ‹file›" below the tabs, or the reason why not

### SCR-WOOD-09 Process chips { #scr-wood-09 }

**Kind:** — · **Use cases:** [UC-WOOD-06](#uc-wood-06) · **Status:** draft

**Purpose.**

Chips live in the model tree of every project type. They are designed here because the woodworking stage is where they first matter.

The menu is a normal menu of the system, not a card in the view, so that it can be used with the arrow keys and closes with Esc. The export has a window of its own, reached from the File menu like Batch export, because it takes no selection and no format. A row stays grey until HackCAD can make its files: the wiring list and the pattern of a casting come with their own tools, and the plans join the cut list once HackCAD can draw them.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/wood"
@Screen(title: "mill stand — HackCAD", id: "SCR-WOOD-09", device: .wide)

// One line of the chip menu.
struct ProcessLine: View {
  var process: String
  var line: String
  var now: Bool = false
  var body: some View {
    let look = process == "print" ? ("cube", "#3578d8") : process == "cut" ? ("hammer", "#b47a00") : process == "laser" ? ("bolt", "#e0444a") : process == "CNC" ? ("gear", "#e0590c") : process == "cast" ? ("square.stack", "#6f839c") : process == "bought" ? ("cart", "#d0479a") : ("lock", "#868e96")
    HStack(spacing: 8) { Image(systemName: look.0).foregroundStyle(look.1).frame(width: 20).background(now ? .separator : .surface); Text(line); Spacer(); Text(process).frame(width: 50, alignment: .leading) }.frame(maxWidth: .infinity)
      .padding(4)
  }
}

// One process of the export window.
struct ExportRow: View {
  var process: String
  var title: String
  var bodies: String
  var reason: String = ""
  var body: some View {
    HStack(spacing: 10) {
      if process == "" { Spacer().frame(width: 74) } else { WoodChip(process: process) }
      VStack(alignment: .leading, spacing: 1) {
        if reason == "" { Text(title).bold() } else { Text(title).foregroundStyle(.secondary) }
        Text(bodies).font(.caption).foregroundStyle(.secondary)
        if reason != "" { Text(reason).font(.caption).foregroundStyle(.secondary) }
      }
      Spacer()
    }
    .padding(8).frame(maxWidth: .infinity)
  }
}

AppWindow(selected: "Pod face", hint: "Click a chip to change how a part is made") tools: {
  WoodTools()
} left: {
  Label("Model tree")
  TabWidget(selection: "Parts") {
    Tab("Parts") {
      HStack(spacing: 6) { Label("Process"); ComboBox(items: ["All", "cut", "laser", "print", "bought", "ref"], currentText: "All").id("E3"); Callout(3) }
      TreeWidget {
        TreeWidgetItem("Mill") { WoodChip(process: "ref") }
        TreeWidgetItem("Cabinet × 5") { WoodChip(process: "cut") }
        TreeWidgetItem("Drawers × 3") { WoodChip(process: "cut") }
        TreeWidgetItem("Pod × 4") { WoodChip(process: "cut") }
        TreeWidgetItem("Pod face") { WoodChip(process: "laser", on: true) }.selected()
        TreeWidgetItem("Controls × 6") { WoodChip(process: "bought") }
        TreeWidgetItem("Enclosure") { WoodChip(process: "print") }
        TreeWidgetItem("Enclosure lid") { WoodChip(process: "print") }
        TreeWidgetItem("Collet rack") { WoodChip(process: "print") }
      }
      .id("E1")
      HStack { Spacer(); Callout(1) }
    }
    Tab("Sketches") { Label("") }
  }
  .frame(maxHeight: .infinity)
  LibraryShelves()
} viewport: {
  ZStack(alignment: .topLeading) {
    Viewport(picture: "SCR-WOOD-09/viewport.svg", cube: "shared/cube-iso.svg")
    VStack { Floating(width: 400) {
      HStack { Spacer(); Callout(2) }
      VStack(alignment: .leading, spacing: 0) {
        ProcessLine(process: "print", line: "3D printed")
        ProcessLine(process: "cut", line: "Cut from stock in the wood shop")
        ProcessLine(process: "laser", line: "Laser cut or engraved from sheet", now: true)
        ProcessLine(process: "CNC", line: "Machined on a CNC")
        ProcessLine(process: "cast", line: "Cast from a pattern, then machined")
        ProcessLine(process: "bought", line: "A library part you buy")
        ProcessLine(process: "ref", line: "Reference only: checked, never made")
      }
      .id("E2")
    } }
    .padding(.leading, 8).padding(.top, 84)
    VStack { Floating(width: 470) {
      HStack(spacing: 8) { Text("By process").font(.headline); Callout(4); Spacer(); Text("✕") }
      VStack(spacing: 0) {
        ExportRow(process: "cut", title: "Cut · 12 parts · cut-list.csv, plans.pdf", bodies: "Cabinet × 5, Drawers × 3, Pod × 4")
        ExportRow(process: "laser", title: "Laser · 1 part · Acrylic, 1-8 in.dxf", bodies: "Pod face")
        ExportRow(process: "print", title: "3D print · 3 parts · mill-stand.3mf", bodies: "Enclosure, Enclosure lid, Collet rack")
        ExportRow(process: "", title: "Electronics · 1 list · wiring-list.csv", bodies: "The wires of the circuit", reason: "Nothing to write yet: HackCAD cannot make this file yet.")
      }
      .frame(maxWidth: .infinity).background(.surface).border(.separator).id("E4")
      HStack(spacing: 8) { Text("Save to"); LineEdit("Documents/HackCAD/exports"); PushButton("Browse…"); Callout(5) }.id("E5")
      HStack(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("Export all", default: true) }
    } }
    .padding(.leading, 416).padding(.top, 362)
  }
} right: {
  Label("Properties")
  VBoxLayout(spacing: 10) {
    Text("Pod face").font(.headline)
    FormLayout {
      FormRow("Process:") { WoodChip(process: "laser") }
      FormRow("Stock:") { ComboBox(items: ["Acrylic, 1/8 in"], currentText: "Acrylic, 1/8 in") }
    }
    Spacer()
  }
  .padding(6).frame(maxHeight: .infinity)
} history: {
  Step(label: "Mill (ref)"); Step(label: "Stock"); Step(label: "Cabinet"); Step(label: "Drawers"); Step(label: "Pod"); Step(label: "Enclosure"); RollbackBar()
}
```

**States.**

- state ref: → the body is drawn grey and see-through, and its chip has a lock icon; a reference from the library or a file has the lock before its name too
- state filtered: → the tree shows a line "Showing print only · Show all", the bodies of that process and their parts, without sketches and steps; a filter whose last body goes returns to "All"
- state nothing to write: a group has no file format yet or no parts ready → its row is grey with the reason below it: "Nothing to write yet: HackCAD cannot make this file yet."; the other rows can be exported
- state fixed: the body is a reference or a footprint from the library or a file → the menu opens with every process greyed and a line at the top, "This is a reference: it is looked at, not made" or "This is a footprint: only its cuts are made"; Insert as changes it
- state folder is there: → "There is a folder ‹name› already. Replace the files in it that have the same names? Its other files stay." with "Keep" and "Replace"; nothing is written before the answer
- state working: → "Writing the files…"; "Cancel" stops it until the first file is written, then "Stopped; no file was written"
- state done: → "‹n› files written into ‹folder›" with "Show in folder", and "Left out: ‹groups›" when some were; "Cancel" becomes "Close"
- state nothing made: every body is ref or bought → "Nothing here is made: every body is a reference or is bought. Click the chip of a body in the model tree to change that."; "Export all" is disabled
- state new body: → its chip starts with the process of the project type: cut for Woodworking, print for 3D print and Electronics, CNC for Machining; a library part inserted as a part has that of its library entry, and a split, pattern or mirrored body that of the body it came from
- state not placed: drawn parts are not placed in Assembly while others are → their row names them after the others, "Not placed in Assembly: ‹names›"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Chip | every body in the model tree, in a column at the right of the names; also in the properties of a selected body | icon and word: "print" blue, "cut" amber, "laser" red, "CNC" orange, "cast" slate, "bought" pink, "ref" grey |
| Chip menu | — | the seven processes, each with its icon, one line and at the right the word of its chip: "Reference only: checked, never made"; the one that the body has is marked; "Process" in the context menu of a body opens the same menu |
| Process filter | top of the model tree | "All" and the processes in use; it is there once the project has a body |
| By process | export window, a window of its own | one row per process with its bodies and its files: "Cut · ‹n› parts · cut-list.csv, plans.pdf", "Laser · 1 part · ‹stock›.dxf", "3D print · ‹n› parts · ‹project›.3mf"; a project with a circuit or a board also has "Electronics · 1 list · wiring-list.csv"; the names of the bodies stand under the title; ‹n› counts each part as often as it is placed |
| Folder | — | "Save to" with the folder the member exported to last, else the folder of the project, and "Browse…" |

</div>

**Entry and exit.**

- click a chip → the menu; choosing a process is one undoable step
- several bodies selected → the change applies to all of them, but for references and footprints among them, which keep theirs; the chip of a body that is not selected changes that body alone
- File ▸ "Export by process…" ▸ "Export all" → writes a folder per process; the command search finds it too
- click a row of the export window → its bodies are selected, so that the view and the tree show them

## UX requirements

### UXR-WOOD-001 Shop words, true sizes { #uxr-wood-001 }

Members speak in nominal sizes and cut in true ones. The screen must always show which is which.

| | Statement |
|---|---|
| C1 | Lengths of a stock and of the parts cut from it MUST be shown as fractions of an inch where they are a whole number of 1/32 in, and with decimals where they are not, such as 0.71 in; a fraction of a stock shows its decimal on hover. |
| C2 | Every stock MUST be shown with its name and its true thickness together. |
| C3 | A workshop term that is also a setting, such as kerf, grain, dado or FAS, MUST have a one-line explanation on hover. |
| V1 | A walk through the listed screens finds no nominal size without its true size and no listed term without its line. |
