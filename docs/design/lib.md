# Library rail, templates, gallery

## Use cases

### UC-LIB-01 Publish a part as a template { #uc-lib-01 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [DLG-LIB-01](#dlg-lib-01), [DLG-LIB-04](#dlg-lib-04), [SCR-LIB-01](#scr-lib-01) | [FL-LIB-02](#fl-lib-02) |

**Serves.** [F-LIB-3](../definition/features/lib.md#f-lib-3-publishing-sample-gallery-space-library) · **Satisfies.** F-LIB-3.AC1, F-LIB-3.AC2, F-LIB-3.AC3

**Goal.** Let others use a part at their own sizes without breaking it.

**Preconditions.**

1. The project is saved and the part has at least one parameter.

**Trigger.** The member clicks Library ▸ Publish as template.

**Main success scenario.**

1. The member picks the library and the shelf (DLG-LIB-01).
2. The member ticks the settings that others may change; the rest show a lock.
3. The member adds named sizes if wanted, and checks the snap points.
4. The member clicks Publish.
5. In a space that asks for approval, the admin opens the request, tries the part and approves it (DLG-LIB-04).
6. The part appears on the shelf with its picture and owner (SCR-LIB-01).

**Alternatives and exceptions.**

- **1a** My library is chosen → no approval: the part is available to the member at once.
- **3a** one of the sizes cannot be built → that row is red and Publish is off until it is corrected or removed.
- **4a** the network drive cannot be reached → "The space library is not reachable", with "Save to My library" and "Try again".
- **5a** the admin does not approve → the owner sees the reason on the part in My library.

**Postconditions and record.** The template is on the shelf with the open settings, the locked values, its owner and its version.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-LIB-02 Insert a part and join it { #uc-lib-02 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-LIB-01](#scr-lib-01), [SCR-LIB-02](#scr-lib-02) | [FL-LIB-01](#fl-lib-01) |

**Serves.** [F-LIB-1](../definition/features/lib.md#f-lib-1-built-in-library-and-templates), [F-LIB-2](../definition/features/lib.md#f-lib-2-insert-as-reference-part-or-footprint) · **Satisfies.** F-LIB-1.AC1, F-LIB-1.AC2, F-LIB-2.AC1, F-LIB-2.AC2, F-LIB-2.AC3, F-LIB-2.AC5, F-LIB-2.AC6

**Goal.** A real part in the right place, with its holes cut where they are needed.

**Preconditions.**

1. A project is open in the Model or Assembly tab.

**Trigger.** The member clicks on the Library rail (SCR-LIB-01).

**Main success scenario.**

1. The member searches "NEMA 17" or opens a shelf.
2. The member picks a size and how to insert it: Reference, Part or Footprint (SCR-LIB-02).
3. The member drags the part onto a face; matching holes and faces light up, and with Footprint the cut shows as a ghost.
4. The member drops it; the most likely way to join is shown.
5. The member presses Enter; missing holes are cut and the part joins the project.

**Alternatives and exceptions.**

- **1a** nothing is found → "No match · Try Import STEP, or Reference box".
- **3a** nothing matches → the part lies on the face at the pointer.
- **4a** another way is wanted → Tab shows the next option, for example rotated by 90°.
- **4b** the part should not be joined → Esc keeps it where it was dropped, not joined.
- **5a** the host is too thin or has no material there → amber note "Two holes miss the part"; the part is still inserted.

**Postconditions and record.** The part is in the tree with its mode chip; a footprint's cut is a step in the history of the host.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-LIB-03 Publish and use a sample project { #uc-lib-03 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [DLG-LIB-02](#dlg-lib-02), [SCR-LIB-03](#scr-lib-03) | [FL-LIB-03](#fl-lib-03) |

**Serves.** [F-LIB-3](../definition/features/lib.md#f-lib-3-publishing-sample-gallery-space-library) · **Satisfies.** F-LIB-3.AC4

**Goal.** Give others a whole project to start from, or start from one.

**Preconditions.**

1. The project is saved.

**Trigger.** The member clicks Project ▸ Publish as sample project, or opens the start screen.

**Main success scenario.**

1. The member picks the gallery and ticks what goes along, such as the motion study and the pin map (DLG-LIB-02).
2. The member clicks Publish; the card appears in the gallery.
3. Another member clicks the card on the start screen (SCR-LIB-03) and then "Start from this".
4. A new project opens with a name based on the sample.

**Alternatives and exceptions.**

- **2a** the network drive cannot be reached → Publish is refused and nothing is written.
- **2b** the space asks for approval → the sample waits until the admin approves it, and others do not see its card before then.
- **3a** the sample was made with a newer HackCAD → "Made with a newer version", and opening it follows the normal rules for newer files.

**Postconditions and record.** The sample is never changed by those who use it.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-LIB-04 Suggest a change to a shared part { #uc-lib-04 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-LIB-01](#scr-lib-01), [DLG-LIB-04](#dlg-lib-04) | [FL-LIB-04](#fl-lib-04) |

**Serves.** [F-LIB-3](../definition/features/lib.md#f-lib-3-publishing-sample-gallery-space-library) · **Satisfies.** F-LIB-3.AC6

**Goal.** Tell the owner about a better size or a mistake.

**Preconditions.**

1. The part is on a space shelf and has another owner.

**Trigger.** The member opens the part's card (SCR-LIB-01) and clicks Suggest change.

**Main success scenario.**

1. The member writes what should change, and attaches a changed copy if there is one.
2. The member clicks Send.
3. The owner sees the suggestion on the card and opens it (DLG-LIB-04).
4. The owner takes it over: the attached copy is saved as a project in the member's suggestions folder and opened, to be changed and published as a new version. Or the owner closes the suggestion with a reply.

**Alternatives and exceptions.**

- **1a** no text → Send is off.

**Postconditions and record.** The suggestion is kept with the part; the part itself changes only when its owner publishes a new version.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-LIB-05 Use a router base or measure a plate { #uc-lib-05 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-LIB-01](#scr-lib-01), [DLG-LIB-03](#dlg-lib-03) | [FL-LIB-05](#fl-lib-05) |

**Serves.** [F-LIB-1](../definition/features/lib.md#f-lib-1-built-in-library-and-templates) · **Satisfies.** F-LIB-1.AC4, F-LIB-1.AC5

**Goal.** The right holes for a router.

**Preconditions.**

1. A table top is being modelled.

**Trigger.** The member opens the Hardware shelf ▸ Router bases.

**Main success scenario.**

1. The member picks the model; its hole pattern and plate size are shown (SCR-LIB-01).
2. The member uses the pattern in the Hole tool or inserts the plate as a footprint.

**Alternatives and exceptions.**

- **1a** the model is not listed → "Measure from my plate" opens DLG-LIB-03.

**Postconditions and record.** The holes match the base; a measured plate is kept in My library.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

## Flows

### FL-LIB-01 Insert, snap and join { #fl-lib-01 }

Use case [UC-LIB-02](#uc-lib-02) · screens [SCR-LIB-01](#scr-lib-01), [SCR-LIB-02](#scr-lib-02)

**Flow chart.**

```mermaid
flowchart TD
  N1(["Part picked from the library"])
  N2{"How is it inserted?"}
  N3["Drag the part; matching geometry lights up"]
  N4["Drag the part; the cut shows as a ghost"]
  N5{"Does something match?"}
  N6["Show the most likely way to join"]
  N7{"Accept?"}
  N8{"Footprint?"}
  N9["Cut the missing holes into the host"]
  N10["Leave the part where it was dropped, not joined"]
  N11(["Part in the tree with its mode chip"]):::done
  N1 --> N2
  N2 -- "Reference or Part" --> N3
  N2 -- "Footprint" --> N4
  N3 --> N5
  N4 --> N5
  N5 -- "yes" --> N6
  N5 -- "no" --> N10
  N6 --> N7
  N7 -- "Enter" --> N8
  N7 -- "Tab: next option" --> N6
  N7 -- "Esc" --> N10
  N8 -- "yes" --> N9
  N8 -- "no" --> N11
  N9 --> N11
  N10 --> N11
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** The proposal appears only after the drop, so it never gets in the way of the drag.

### FL-LIB-02 Publish and approve { #fl-lib-02 }

Use case [UC-LIB-01](#uc-lib-01) · screens [DLG-LIB-01](#dlg-lib-01), [DLG-LIB-04](#dlg-lib-04), [SCR-LIB-01](#scr-lib-01)

**Flow chart.**

```mermaid
flowchart TD
  N1(["Publish as template"])
  N2["Tick the open settings, add sizes, check snap points"]
  N3{"Do all sizes build?"}
  N4{"Which library?"}
  N5(["Available to the member at once"]):::done
  N6{"Does the space ask for approval?"}
  N7["The admin tries the part"]
  N8{"Approved?"}
  N9(["On the shelf for everyone, with picture and owner"]):::done
  N10(["Back to the owner with the reason"]):::done
  N1 --> N2
  N2 --> N3
  N3 -- "yes" --> N4
  N3 -- "no: correct the red rows" --> N2
  N4 -- "My library" --> N5
  N4 -- "Space library" --> N6
  N6 -- "yes" --> N7
  N6 -- "no" --> N9
  N7 --> N8
  N8 -- "yes" --> N9
  N8 -- "no" --> N10
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** Approval is off by default and is a setting of the space library, which its admin turns on in Settings (DLG-SHELL-03). Without it a part goes from "Publish" straight to the shelf.

### FL-LIB-03 Publish and use a sample project { #fl-lib-03 }

Use case [UC-LIB-03](#uc-lib-03) · screens [DLG-LIB-02](#dlg-lib-02), [SCR-LIB-03](#scr-lib-03)

**Flow chart.**

```mermaid
flowchart TD
  N1(["The member clicks Project ▸ Publish as sample project, or opens the start…"])
  N2["The member picks the gallery and ticks what goes along, such as the motion…"]
  N3["The member clicks Publish; the card appears in the gallery"]
  N4{"the network drive cannot be reached?"}
  N5["Another member clicks the card on the start screen (SCR-LIB-03) and then…"]
  N6{"the sample was made with a newer HackCAD?"}
  N7["A new project opens with a name based on the sample"]
  N8(["The sample is never changed by those who use it"]):::done
  N9(["Publish is refused and nothing is written"]):::done
  N10(["'Made with a newer version', and opening it follows the normal rules for…"]):::done
  N1 --> N2
  N2 --> N3
  N3 --> N4
  N4 -- "yes" --> N9
  N4 -- "no" --> N5
  N5 --> N6
  N6 -- "yes" --> N10
  N6 -- "no" --> N7
  N7 --> N8
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** _Timing, concurrency, what happens when the app is closed mid-task._

### FL-LIB-04 Suggest a change to a shared part { #fl-lib-04 }

Use case [UC-LIB-04](#uc-lib-04) · screens [SCR-LIB-01](#scr-lib-01), [DLG-LIB-04](#dlg-lib-04)

**Flow chart.**

```mermaid
flowchart TD
  N1(["The member opens the part's card (SCR-LIB-01) and clicks Suggest change"])
  N2["The member writes what should change, and attaches a changed copy if there is…"]
  N3{"no text?"}
  N4["The member clicks Send"]
  N5["The owner sees the suggestion on the card and opens it (DLG-LIB-04)"]
  N6["The owner saves the attached copy as a project and publishes it as a new version, or closes the suggestion with a reply"]
  N7(["The suggestion is kept with the part; the part itself changes only when its…"]):::done
  N8(["Send is off"]):::done
  N1 --> N2
  N2 --> N3
  N3 -- "yes" --> N8
  N3 -- "no" --> N4
  N4 --> N5
  N5 --> N6
  N6 --> N7
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** _Timing, concurrency, what happens when the app is closed mid-task._

### FL-LIB-05 Use a router base or measure a plate { #fl-lib-05 }

Use case [UC-LIB-05](#uc-lib-05) · screens [SCR-LIB-01](#scr-lib-01), [DLG-LIB-03](#dlg-lib-03)

**Flow chart.**

```mermaid
flowchart TD
  N1(["The member opens the Hardware shelf ▸ Router bases"])
  N2["The member picks the model; its hole pattern and plate size are shown…"]
  N3{"the model is not listed?"}
  N4["The member uses the pattern in the Hole tool or inserts the plate as a…"]
  N5(["The holes match the base; a measured plate is kept in My library"]):::done
  N6(["'Measure from my plate' opens DLG-LIB-03"]):::done
  N1 --> N2
  N2 --> N3
  N3 -- "yes" --> N6
  N3 -- "no" --> N4
  N4 --> N5
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** _Timing, concurrency, what happens when the app is closed mid-task._

## Screens

### DLG-LIB-01 Publish as template { #dlg-lib-01 }

**Kind:** — · **Use cases:** [UC-LIB-01](#uc-lib-01) · **Status:** draft

**Purpose.** The dialog asks what others may change; everything else is locked. All named sizes are built before anything is published.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
@Screen(title: "Publish as template", id: "DLG-LIB-01", device: .fit, chrome: "windows", window: "dialog")

struct Setting: View {
  var name: String
  var label: String
  var low: String = ""
  var high: String = ""
  var body: some View {
    HStack(spacing: 8) {
      CheckBox(name, checked: true).frame(width: 90)
      LineEdit(label).frame(width: 150)
      LineEdit(low).frame(width: 64)
      LineEdit(high).frame(width: 64)
    }
  }
}
struct LockedSetting: View {
  var name: String
  var body: some View { HStack(spacing: 8) { CheckBox(name).frame(width: 90); Image(systemName: "lock").font(.caption) } }
}
struct SizeRow: View {
  var cells: [String]
  var body: some View {
    HStack(spacing: 8) {
      ForEach(cells) { c in LineEdit(c).frame(width: 66) }
      Text("✓").bold().foregroundStyle(.green)
    }
  }
}

VBoxLayout(alignment: .leading, spacing: 12) {
  HStack(alignment: .top, spacing: 24) {
    VStack(alignment: .leading, spacing: 10) {
      HStack(spacing: 8) { Label("Library:").frame(width: 50); HStack(spacing: 12) { RadioButton("My library"); RadioButton("HackPGH shared library", checked: true) }.id("E2"); Callout(2) }
      HStack(spacing: 8) {
        VStack(alignment: .leading, spacing: 8) {
          HStack(spacing: 8) { Label("Name:").frame(width: 50); LineEdit("Gridfinity bin").frame(width: 300) }
          HStack(spacing: 8) { Label("Shelf:").frame(width: 50); ComboBox(items: ["Hardware", "Printer parts", "Storage"], currentText: "Storage").frame(width: 300) }
          HStack(spacing: 8) { Label("Tags:").frame(width: 50); LineEdit("gridfinity, bin, drawer").frame(width: 300) }
        }
        .id("E1")
        Callout(1)
      }
      Separator()
      HStack(spacing: 8) { Text("Settings others can change").bold(); Callout(3) }
      VStack(alignment: .leading, spacing: 6) {
        HStack(spacing: 8) {
          Text("Parameter").foregroundStyle(.secondary).frame(width: 90, alignment: .leading); Text("Label").foregroundStyle(.secondary).frame(width: 150, alignment: .leading)
          Text("Smallest").foregroundStyle(.secondary).frame(width: 64, alignment: .leading); Text("Largest").foregroundStyle(.secondary).frame(width: 64, alignment: .leading)
        }
        Setting(name: "units_x", label: "Cells wide", low: "1", high: "6")
        Setting(name: "units_y", label: "Cells deep", low: "1", high: "4")
        Setting(name: "units_h", label: "Height units", low: "2", high: "12")
        Setting(name: "dividers", label: "Dividers", low: "0", high: "5")
        HStack(spacing: 8) { CheckBox("magnets", checked: true).frame(width: 90); LineEdit("Magnets").frame(width: 150) }
        LockedSetting(name: "grid"); LockedSetting(name: "unit_h"); LockedSetting(name: "wall")
      }
      .id("E3")
    }
    .frame(width: 440)
    VStack(alignment: .leading, spacing: 10) {
      HStack(alignment: .bottom, spacing: 10) { HStack(alignment: .bottom, spacing: 10) { Image("DLG-LIB-01/bin.svg").resizable().frame(width: 280, height: 170).border(.separator); PushButton("Take again") }.id("E8"); Callout(8) }
      HStack(spacing: 8) { Text("Snap points").bold(); Callout(5) }
      VStack(alignment: .leading, spacing: 4) {
        ListWidget { ListWidgetItem("foot centre"); ListWidgetItem("base corner").selected() }.frame(width: 280)
        Text("Click a hole, axis or face to add one").font(.caption).foregroundStyle(.secondary)
      }
      .id("E5")
      HStack(spacing: 8) { HStack(spacing: 8) { Label("Cuts into its host:").frame(width: 110); ComboBox(items: ["None", "Magnet holes"], currentText: "None").frame(width: 162) }.id("E6"); Callout(6) }
      HStack(spacing: 8) { HStack(spacing: 8) { Label("Dimension source:").frame(width: 110); LineEdit("Measured by me").frame(width: 162) }.id("E7"); Callout(7) }
    }
    .frame(width: 420)
  }
  Separator()
  HStack(spacing: 8) { Text("Sizes").bold(); Callout(4) }
  VStack(alignment: .leading, spacing: 6) {
    HStack(spacing: 8) { ForEach(["Name", "units_x", "units_y", "units_h", "dividers", "magnets"]) { c in Text(c).foregroundStyle(.secondary).frame(width: 66, alignment: .leading) } }
    SizeRow(cells: ["Screws", "1", "1", "3", "0", "Yes"])
    SizeRow(cells: ["Bits", "2", "1", "3", "1", "Yes"])
    SizeRow(cells: ["Drivers", "3", "1", "6", "0", "Yes"])
  }
  .id("E4")
  HStack(spacing: 8) { Spacer(); PushButton("Send for approval", default: true).id("E9"); Callout(9) }
}
.padding(16).frame(width: 920)
```

**States.**

- no parameters: "Add at least one parameter to let others change the size · Parameters", the link opening the Parameters panel; publishing with everything locked is possible.
- a size fails: the row is red with the failing step; Publish is off.
- the name exists on the shelf: the owner reads "<name> is yours already: this publishes a new version of it"; other members read "<name> is already there, shared by <owner> · Choose another name" and Publish is off.
- library not writable: "You can't write to the space library · Save to My library".

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Part, name, shelf and tags | fields | the part list holds the open project's parts, the chosen one first; the shelf list comes from the project type's shelves. |
| Library | "My library" or "Space library" | Space library is off when no space folder is chosen in Settings. |
| Settings others can change | one row per parameter with a tick, a label, and an optional smallest and largest value | none is ticked at first; unticked ones show a lock; an inserted copy keeps to the smallest and largest value. |
| Sizes | table of named rows, with Add size and Remove size | one column per ticked setting; each row is built in the background and gets a tick or "Does not build" with the reason in its tip. |
| Snap points | list with names | click a hole, axis or face in the viewport to add one. Not built yet: a muted line in the dialog says that snap points, the cut and the picture come in a later version. |
| Cuts into its host | steps picked as the footprint | optional. Not built yet (see E5). |
| Dimension source | field | plain text, "Measured by me" as its placeholder; a link is not offered, because the library shows sources as plain text only. |
| Picture | taken from the current view | "Take again". Not built yet (see E5). |
| Publish | button | "Send for approval" when the space asks for approval; off, with the reason in its tip, while sizes are built, without a name, or when a size fails; afterwards a line says where the template went and Cancel becomes Close. |

</div>

**Entry and exit.**

- entry: Project ▸ Publish as template…, "Publish a part to this shelf" on an empty shelf (SCR-LIB-01 S2), or Make template… in the Parameters panel's menu.

### DLG-LIB-02 Publish as sample project { #dlg-lib-02 }

**Kind:** — · **Use cases:** [UC-LIB-03](#uc-lib-03) · **Status:** draft

**Purpose.** Unlike a template, a sample takes the whole project, with its studies and pin map.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
@Screen(title: "Publish as sample project", id: "DLG-LIB-02", device: .fit, chrome: "windows", window: "dialog")

VBoxLayout(alignment: .leading, spacing: 14) {
  HStack(alignment: .top, spacing: 24) {
    VStack(alignment: .leading, spacing: 12) {
      HStack(spacing: 8) { Label("Gallery:").frame(width: 66); ComboBox(items: ["HackPGH gallery", "My samples"], currentText: "HackPGH gallery").frame(width: 260).id("E2"); Callout(2) }
      HStack(spacing: 8) {
        VStack(alignment: .leading, spacing: 8) {
          HStack(spacing: 8) { Label("Title:").frame(width: 66); LineEdit("Flying toaster").frame(width: 260) }
          HStack(alignment: .top, spacing: 8) { Label("Description:").frame(width: 66); PlainTextEdit(plainText: "A desk toy with flapping wings, driven by one small gear motor.", rows: 3).frame(width: 260) }
        }
        .id("E1")
        Callout(1)
      }
      HStack(spacing: 8) { Text("Include").bold(); Callout(3) }
      VStack(alignment: .leading, spacing: 8) {
        HStack(spacing: 8) { CheckBox("Motion study", checked: true).frame(width: 110); Text("the flapping wings and their drive").foregroundStyle(.secondary) }
        HStack(spacing: 8) { CheckBox("Print plates", checked: true).frame(width: 110); Text("the parts laid out to print").foregroundStyle(.secondary) }
        HStack(spacing: 8) { CheckBox("Pin map", checked: true).frame(width: 110); Text("which wire goes to which pin").foregroundStyle(.secondary) }
      }
      .id("E3")
    }
    .frame(width: 380)
    VStack(alignment: .leading, spacing: 8) {
      HStack(spacing: 8) { Text("Picture").bold(); Callout(4) }
      VStack(alignment: .leading, spacing: 8) {
        Image("DLG-LIB-02/toaster.svg").resizable().frame(width: 300, height: 170).border(.separator)
        HStack(spacing: 12) { RadioButton("From the current view"); RadioButton("Moving", checked: true) }
      }
      .id("E4")
    }
  }
  HStack(spacing: 8) { Spacer(); PushButton("Publish", default: true).id("E5"); Callout(5) }
}
.padding(16).frame(width: 740)
```

**States.**

- unsaved changes: "Save the project first", with Save and continue.
- linked files outside the project: a list of the files; "A copy is included".

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Title and description | fields | filled from the project. |
| Gallery | the space's gallery or My samples | the space's only when its folder was reached; a space sample is in the gallery at once, or, in a space that asks for approval (DLG-SHELL-03.E8), waits for the admin. |
| Include | Motion study, Print plates, Pin map | only what the project has; ticked by default. |
| Picture | from the current view, or moving if the motion study is included | — |
| Publish | button | "Publishing…" while the sample is written; the dialog can be closed meanwhile, and a refusal says why. |

</div>

**Entry and exit.**

- entry: Project ▸ Publish as sample project.

### DLG-LIB-03 Measure from my plate { #dlg-lib-03 }

**Kind:** — · **Use cases:** [UC-LIB-05](#uc-lib-05) · **Status:** draft

**Purpose.**

A short guided form: which shape, which sizes, where the holes are. The result goes to My library as a normal part, whose footprint cuts its screw holes and its opening.

The middle of a hole cannot be touched with calipers, so the member may measure from outer edge to outer edge of two opposite holes; the program takes off one hole and shows the bolt circle it worked out.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
@Screen(title: "Measure from my plate", id: "DLG-LIB-03", device: .fit, chrome: "windows", window: "dialog")

VBoxLayout(alignment: .leading, spacing: 14) {
  HStack(alignment: .top, spacing: 24) {
    VStack(alignment: .leading, spacing: 12) {
      HStack(spacing: 8) { Label("Shape:").frame(width: 120); HStack(spacing: 12) { RadioButton("Round", checked: true); RadioButton("Rectangular") }.id("E1"); Callout(1) }
      HStack(spacing: 8) { HStack(spacing: 8) { Label("1  Diameter:").frame(width: 120); LineEdit("6 in").frame(width: 130) }.id("E2"); Callout(2) }
      HStack(spacing: 8) { HStack(spacing: 8) { Label("2  Thickness:").frame(width: 120); LineEdit("1/4 in").frame(width: 130) }.id("E3"); Callout(3) }
      HStack(spacing: 8) { Text("Holes").bold(); Callout(4) }
      VStack(alignment: .leading, spacing: 8) {
        HStack(spacing: 8) { Label("Number:").frame(width: 120); SpinBox(value: 4).frame(width: 130) }
        HStack(spacing: 8) { Label("3  Hole size:").frame(width: 120); LineEdit("3/16 in").frame(width: 130) }
        HStack(spacing: 8) { Label("").frame(width: 120); HStack(spacing: 12) { RadioButton("On a bolt circle", checked: true); RadioButton("By X and Y") } }
        HStack(spacing: 8) { Label("4  Bolt circle:").frame(width: 120); LineEdit("5 11/16 in").state(.focused).frame(width: 130) }
        HStack(spacing: 8) { Label("").frame(width: 120); CheckBox("Edge to edge", checked: true) }
        Text("Measure from edge to edge of opposite holes").font(.caption).foregroundStyle(.secondary)
        Text("Bolt circle: 5 1/2 in").font(.caption).foregroundStyle(.secondary)
      }
      .id("E4")
      HStack(spacing: 8) { HStack(spacing: 8) { Label("5  Centre opening:").frame(width: 120); LineEdit("1 1/4 in").frame(width: 130) }.id("E5"); Callout(5) }
      HStack(spacing: 8) { HStack(spacing: 8) { Label("Name:").frame(width: 120); LineEdit("My router plate").frame(width: 170) }.id("E6"); Callout(6) }
    }
    .frame(width: 340)
    HStack(alignment: .top, spacing: 8) { Image("DLG-LIB-03/plate.svg").resizable().frame(width: 400, height: 336).border(.separator).id("E7"); Callout(7) }
  }
  Text("Everything is measured · Save puts the plate into My library")
  HStack(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("Save", default: true) }
}
.padding(16).frame(width: 830)
```

**States.**

- incomplete: Save is off and a line under the form names the first missing measure and how to take it, "Next: 3 Hole size · …".
- holes outside the plate: the holes are red in the picture, "This hole is outside the plate", and Save is off.
- name taken: "The library already has a part with this name · Choose another one", and Save is off.

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Shape | Round or Rectangular | changes which sizes are asked for and the picture. |
| Size | diameter, or width, height and corner radius | square corners have the radius 0. |
| Thickness | value | every measure takes a length in any unit, or a sum of lengths. |
| Holes | number from 1 to 12, hole size, and either "On a bolt circle" with its diameter or "By X and Y" with both for each hole, measured from the middle of the plate | "Measure from edge to edge of opposite holes" helps with the bolt circle. |
| Centre opening | diameter | optional. |
| Name | field | "My router plate", or the next free name after it ("My router plate 2"). |
| Live picture | plate drawn to scale with the numbers of the measures | the place to measure next is highlighted; before there is a size it shows an example plate. |

</div>

**Entry and exit.**

- entry: Measure from my plate on the Router bases shelf.
- Tab moves through the measures in the order of the numbers in the picture.
- "Edge to edge" accepts the outer distance of two opposite holes and works out the bolt circle, which is shown under it; it is off for an odd number of holes, which has no opposite ones.
- Save puts the plate into My library with the source "Measured by me" and the date, closes the dialog and shows the part on its shelf; Cancel saves nothing.

### DLG-LIB-04 Review a request or a suggestion { #dlg-lib-04 }

**Kind:** — · **Use cases:** [UC-LIB-01](#uc-lib-01), [UC-LIB-04](#uc-lib-04) · **Status:** draft

**Purpose.** The same dialog serves the admin of the space library and the owner of a part.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/param"
@Screen(title: "Review a request or a suggestion", id: "DLG-LIB-04", device: .fit, chrome: "none")

struct Entry: View {
  var name: String
  var from: String
  var date: String
  var on: Bool = false
  var body: some View {
    VStack(alignment: .leading, spacing: 1) { Text(name).bold(); Text("\(from) · \(date)").font(.caption).foregroundStyle(.secondary) }
      .padding(7).frame(width: 220, alignment: .leading).border(on ? .blue : .separator, width: on ? 2 : 1)
  }
}
struct Change: View {
  var what: String
  var old: String
  var new: String
  var body: some View { HStack(spacing: 8) { Text(what).frame(width: 110, alignment: .leading); Text(old).foregroundStyle(.secondary).frame(width: 70, alignment: .leading); Text(new).bold().frame(width: 90, alignment: .leading) } }
}

VStack(alignment: .leading, spacing: 14) {
  Text("The admin of the space library: a part waiting for approval").foregroundStyle(.secondary)
  DialogWindow(title: "Review a request or a suggestion", width: 860) {
    HStack(alignment: .top, spacing: 18) {
      VStack(alignment: .leading, spacing: 8) {
        HStack(spacing: 8) { Text("Waiting for approval").bold(); Callout(1) }
        VStack(alignment: .leading, spacing: 0) {
          Entry(name: "Gridfinity bin", from: "Ana", date: "12 Dec", on: true)
          Entry(name: "Battery box", from: "Print corner", date: "11 Dec")
          Entry(name: "Shelf pin jig", from: "Wood shop", date: "9 Dec")
        }
        .background(.surface).id("E1")
      }
      VStack(alignment: .leading, spacing: 8) {
        HStack(spacing: 8) { Text("Gridfinity bin").bold(); Callout(2) }
        HStack(alignment: .top, spacing: 14) {
          Image("DLG-LIB-04/bin.svg").resizable().frame(width: 280, height: 170).border(.separator)
          VStack(alignment: .leading, spacing: 8) {
            HStack(spacing: 8) { Label("Size:").frame(width: 76); ComboBox(items: ["2 x 1 x 3", "4 x 2 x 6"], currentText: "2 x 1 x 3").frame(width: 100) }
            HStack(spacing: 8) { Label("Cells wide:").frame(width: 76); Label("2") }
            HStack(spacing: 8) { Label("Cells deep:").frame(width: 76); Label("1") }
            HStack(spacing: 8) { Label("Height units:").frame(width: 76); Label("3") }
            HStack(spacing: 8) { Label("Magnets:").frame(width: 76); Label("Yes") }
          }
        }
        .id("E2")
        HStack(spacing: 8) { Text("What changed").bold(); Callout(3) }
        VStack(alignment: .leading, spacing: 5) {
          HStack(spacing: 8) { Text("").frame(width: 110); Text("Old").foregroundStyle(.secondary).frame(width: 70, alignment: .leading); Text("New").foregroundStyle(.secondary) }
          Change(what: "Magnets", old: "locked", new: "can change")
          Change(what: "wall", old: "1 mm", new: "1.2 mm")
        }
        .id("E3")
      }
    }
    Divider()
    HStack(spacing: 8) { HStack(spacing: 8) { Spacer(); Label("Reason:"); LineEdit("").frame(width: 300); PushButton("Return with reason").disabled(); PushButton("Approve", default: true) }.id("E4"); Callout(4) }
  }
  Text("The owner of a part: a suggestion").foregroundStyle(.secondary)
  DialogWindow(title: "Review a request or a suggestion", width: 860) {
    HStack(alignment: .top, spacing: 18) {
      VStack(alignment: .leading, spacing: 8) {
        Text("Suggestions").bold()
        VStack(alignment: .leading, spacing: 0) { Entry(name: "Round base, 4 holes", from: "Wood shop", date: "13 Dec", on: true) }.background(.surface)
      }
      VStack(alignment: .leading, spacing: 8) {
        Text("Round base, 4 holes").bold()
        Image("SCR-LIB-01/round.svg").resizable().frame(width: 124, height: 80).border(.separator)
      }
    }
    Divider()
    HStack(spacing: 8) { HStack(spacing: 8) { Label("Reply:"); LineEdit("").frame(width: 360); PushButton("Close with reply"); PushButton("Take over", default: true) }.id("E5"); Callout(5) }
  }
}
.padding(6)
```

**States.**

- empty: "Nothing to review".
- the part cannot be built here: red mark, and Approve is off.
- a change cannot be written to the space folder: a line at the bottom with the reason.

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Request list | parts waiting for approval (admin only), and below them the suggestions on one's own parts (owner) | name, author, date; an owner who is not the admin sees only the suggestions. |
| Preview | the part's picture in the chosen size, a size chooser and the settings of that size | each size is built when it is chosen; the settings are shown, not changed. |
| What changed | for a new version | changed settings, sizes and values, old and new. |
| Reason, Return with reason, Approve | for the admin | the reason is required when returning; whether the space asks for approval is set in DLG-SHELL-03. |
| Suggestion text, Take over, Reply, Close with reply | for the owner of a suggestion | Take over saves the attached copy as a project in the member's suggestions folder, opens it (asking to save the open project first) and marks the suggestion taken; it is off when no copy is attached; Close needs a reply. |

</div>

**Entry and exit.**

- entry: the badge on the Space chip in SCR-LIB-01, there only while a part waits for the admin or a suggestion for its owner.

### SCR-LIB-01 Library rail { #scr-lib-01 }

**Kind:** — · **Use cases:** [UC-SKETCH-11](sketch.md#uc-sketch-11), [UC-LIB-01](#uc-lib-01), [UC-LIB-02](#uc-lib-02), [UC-LIB-04](#uc-lib-04), [UC-LIB-05](#uc-lib-05) · **Status:** draft

**Purpose.**

The rail on the left holds every ready-made part. What is shown first depends on the project type, and nothing is out of reach: the search always covers all shelves.

The details of a part open inside the rail, in place of the cards, so the viewport stays clear; "Back to the parts" returns to the same list. The source of the dimensions is plain text, never a link: a library file that holds a link is not read at all.

**While a sketch is open (SRC-44).** A part cannot be inserted into a sketch, but its shape is often just what the sketch needs: the hexagon of a nut, or the slot for one that stands on edge. The details therefore offer the shape in place of the insert choice, with a picture for each side, because which side is meant is easier to see than to say.

**Router bases (SRC-15, SRC-18).** What a member wants to know of a router base is not its size but which screws hold it and where they sit, so the card and the details say that first. A router that is not on the shelf is measured with Measure from my plate, which stands where the member notices that it is missing.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/param"
@Screen(title: "router-table-top — HackCAD", id: "SCR-LIB-01", device: .wide)

AppWindow(type: "Woodworking", hint: "Drag a part into the viewport or onto a face") tools: {
  ToolButton("Sketch"); ToolButton("Push-pull"); ToolButton("Cut from stock"); ToolButton("Joinery"); ToolButton("Hole"); ToolButton("Engrave"); ToolButton("Pattern")
  ToolButton("Insert part", checked: true)
} left: {
  Label("Model tree")
  TabWidget(selection: "Parts") {
    Tab("Parts") { TreeWidget { TreeWidgetItem("Table top") { ProcessChip(process: "cut") } } }
    Tab("Sketches") { Label("") }
  }
  .frame(height: 120)
  Label("Library")
  HStack(spacing: 4) { LineEdit("", placeholderText: "Search parts and sizes").frame(width: 212).id("E1"); Callout(1) }
  HStack(spacing: 4) { HStack(spacing: 4) { PushButton("My library", checked: true); PushButton("Space", checked: true); PushButton("Built-in", checked: true) }.id("E8"); Callout(8) }
  HStack(alignment: .top, spacing: 4) {
    TreeWidget {
      TreeWidgetItem("Lumber")
      TreeWidgetItem("Sheet goods")
      TreeWidgetItem("Hardware")
      TreeWidgetItem("Router bases").selected()
      TreeWidgetItem("All shelves")
    }
    .frame(width: 212).id("E2")
    Callout(2)
  }
  VStack(alignment: .leading, spacing: 5) {
    HStack(spacing: 4) { LibCard(picture: "SCR-LIB-01/insert.svg", name: "Router base Milwaukee, 5 1/2 in circle", size: "#8-32 · 4 holes", selected: true, width: 212).id("E3"); Callout(3) }
    LibCard(picture: "SCR-LIB-01/compact.svg", name: "My compact router", size: "3 holes", width: 212)
    LibCard(picture: "SCR-LIB-01/insert.svg", name: "Insert plate Woodhaven 147", size: "Opening 3 5/8 in", width: 212)
  }
  HStack(spacing: 4) { PushButton("Measure from my plate").id("E7"); Callout(7) }
  Spacer()
} viewport: {
  ZStack(alignment: .topLeading) {
    Viewport(picture: "SCR-LIB-01/viewport.svg", cube: "shared/cube-iso.svg")
    At(x: 8, y: 8) { Popup(width: 330, edge: .blue) {
      VStack(alignment: .leading, spacing: 5) {
        Text("In the rail, in place of the cards, after a click on one:").font(.caption).foregroundStyle(.secondary)
        HStack(spacing: 8) { PushButton("Back to the parts"); Spacer(); Callout(4) }
        Text("Router base Milwaukee, 5 1/2 in circle").font(.headline)
        Image("SCR-LIB-01/insert.svg").resizable().frame(width: 120, height: 78)
        Text("Screw: #8-32")
        Text("4 holes of 0.177 in")
        Text("Bolt circle: 5 1/2 in")
        Text("Centre opening: 2 1/2 in")
        HStack(spacing: 8) { Label("Depth:").frame(width: 70); LineEdit("3/4 in").frame(width: 130) }
        HStack(spacing: 8) { Label("Insert as:").frame(width: 70); SegmentedControl(items: ["Reference", "Part", "Footprint"], selection: "Footprint").frame(width: 220) }
        VStack(alignment: .leading, spacing: 4) {
          HStack(spacing: 6) { Text("With a sketch open, in place of Insert as:").font(.caption).foregroundStyle(.secondary); Callout(9) }
          Label("Seen from:")
          HStack(alignment: .top, spacing: 6) {
            VStack(spacing: 2) { Image("SCR-LIB-01/seen-top.svg").resizable().frame(width: 40, height: 28); PushButton("Top", checked: true).frame(width: 60) }
            VStack(spacing: 2) { Image("SCR-LIB-01/seen-front.svg").resizable().frame(width: 40, height: 28); PushButton("Front").frame(width: 60) }
            VStack(spacing: 2) { Image("SCR-LIB-01/seen-front.svg").resizable().frame(width: 40, height: 28); PushButton("Side").frame(width: 60) }
          }
          CheckBox("With inner edges")
          HStack(spacing: 6) { PushButton("Add to this sketch"); PushButton("Show as reference") }
          Text("Only its shape comes in, the part is not added to the project").font(.caption)
        }
        .padding(5).border(.separator).cornerRadius(3).id("E9")
        HStack(spacing: 8) { Spacer(); PushButton("Insert") }
        HStack(spacing: 8) { HStack(spacing: 8) { Text("Shared by Ana"); PushButton("Suggest change") }.id("E6"); Callout(6) }
        Text("Dimensions from JessEm Tool Company, Rout-R-Plate user manual, pages 4 to 6")
        HStack(spacing: 6) { Text("Check against the maker's datasheet before you cut.").font(.caption).foregroundStyle(.secondary).id("E5"); Callout(5) }
      }
      .frame(width: 310).id("E4")
    } }
  }
} right: {
  Label("Properties")
  VBoxLayout { Text("Select something to see its settings").foregroundStyle(.secondary); Spacer() }.padding(6).frame(maxHeight: .infinity)
} history: {
  Step(label: "Stock: MDF"); Step(label: "Cut: Table top"); Step(label: "Pocket: slots"); Step(label: "Hole: opening")
  RollbackBar()
}
```

**States.**

- no results: "No match for 'nema 99' · Show all shelves · Import STEP · Reference box".
- shelf empty: "Nothing here yet · Publish a part to this shelf".
- search shows parts of other shelves: each result names its shelf.
- space library not reachable: a grey line under the chips "Space library offline · parts already used in projects still work" and Retry; the shelves show the parts as last read.
- sent to the space: a line under the chips for each of the member's own parts, "<name>: Waiting for approval", or "<name>: returned · <reason>"; other members do not see them.
- shape not available: while the outlines are being made the sides and both buttons are grey; a side from which the part has no outline that can be used is grey, with the reason as its hover text; a shape with curves that cannot have rules comes in held together as one, and a line says so.

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Search box | top of the rail | finds names, sizes, tags and standards on all shelves; results from the project type's shelves come first. |
| Shelves | a tree: with a tool set chosen in the switcher, its shelves; in Model, those of the project type and of each tool set that is on | for 3D print: Hardware, Printer parts, Storage; Motion and Electronics with their tool sets; "All shelves" at the end; for woodworking: Lumber, Sheet goods, Hardware and Router bases, side by side. |
| Part card | picture, name and the middle one of its sizes; for a part without sizes its screw and number of holes, or its opening; in search results also its shelf | click it, or Enter on it, to open its details. |
| Details | a page of the rail in place of the cards: name, picture, size list (left out for a part without sizes), for a router base or plate its screw, its holes, its bolt circle where it has one and its centre opening, the settings of the chosen size, the insert choice, "Dimensions from …" naming the source as plain text, "Back to the parts", and for the admin on a space part with a kept earlier version "Bring back version <n>" | — |
| Check note | under the source | "Check against the maker's datasheet before you cut." |
| Owner line | on shared parts | "Shared by Ana", with Suggest change, which opens a box under it: the suggestion's text, a changed copy chosen from the open project's parts (or none), and Send; Suggest change is off, saying why, on one's own part or a part with no owner. |
| Measure from my plate | button under the cards of the Router bases shelf | opens DLG-LIB-03; on the shelf Boards, Measure my display in the same place opens DLG-ELEC-08; neither is shown on other shelves or while a search is on. |
| My library / Space / Built-in | filter chips under the search | all on by default; Space is off, and its tip says why, when no space folder is chosen; for the admin a badge after Space with the number of parts waiting, and for an owner the number of open suggestions on their parts, both counted in one badge, which is left out when nothing waits (DLG-LIB-04 I1). |
| Shape for the sketch | in E4 in place of the insert choice, only while a sketch is open | "Seen from" with three pictures of the part's outline at the chosen size: Top, Front, Side; the tick "With inner edges", off at first; then the buttons Add to this sketch and Show as reference, and the line "Only its shape comes in, the part is not added to the project". |

</div>

**Entry and exit.**

- entry: a click on the rail; below 1440 px window width the rail is an icon strip that opens over the viewport.
- typing filters after each key; Enter opens the first result.
- drag a card into the viewport or onto a face → SCR-LIB-02.
- double-click a card → the part is placed at the origin, or on the selected face.
- while a sketch is open: Add to this sketch or Show as reference in E9 puts the shape on the pointer, held at the part's centre; it snaps to points of the sketch and to its origin; R turns it by 90°, M mirrors it, a click or Enter places it as one step of undo and Esc leaves it out; a card dragged onto the canvas asks first (DLG-SKETCH-05); double-click a card opens its details; the picked size and side are kept for the next time in the same sketch.

### SCR-LIB-02 Insert and join panel { #scr-lib-02 }

**Kind:** — · **Use cases:** [UC-LIB-02](#uc-lib-02) · **Status:** draft

**Purpose.**

The panel appears while a library part is being placed and again when an inserted part is selected. The mode chip keeps the choice visible in the tree.

As built (#56), the panel is the details page of the Library rail (SCR-LIB-01 E4): the size list, the open settings with the
locked ones under a padlock, Insert as with its line, and Insert. Choosing an
inserted part does not bring the panel back: its mode is changed on its row in the tree (E8). The mockup shows the panel as
designed, beside the view.

As built (#65), a part is dragged from the rail into the view, with the ghost cut (E5), and is added with Enter; the travel
envelope (E9) is switched in the machine's menu in the tree, for as long as the project is open, rather than on the panel. The snap
marks, the matched colours, the join proposal with Tab, the list of hosts and typed places (E4, E6, E7, S2, A1) are still to come.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/param"
@Screen(title: "cam-slider — HackCAD", id: "SCR-LIB-02", device: .wide)

AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", units: "mm · 0.01 · printer: Prusa MK4", selected: "NEMA 17 stepper", hint: "Enter accepts · Tab for next · Esc leaves the part where it is") tools: {
  PrintTools(active: "Insert part")
} left: {
  Label("Model tree")
  TabWidget(selection: "Parts") {
    Tab("Parts") {
      TreeWidget {
        TreeWidgetItem("Far end plate") { ProcessChip(process: "print") }
        TreeWidgetItem("Carriage") { ProcessChip(process: "print") }
        TreeWidgetItem("2040 V-slot rail") { ProcessChip(process: "bought") }
        TreeWidgetItem("NEMA 17 stepper") { PushButton("Footprint").id("E8"); Callout(8) }
      }
    }
    Tab("Sketches") { Label("") }
  }
  .frame(maxHeight: .infinity)
  Label("Library")
  VStack(alignment: .leading, spacing: 4) {
    HStack(spacing: 6) { PushButton("Back to the parts") }
    Text("NEMA 17 stepper").bold()
    HStack(spacing: 4) { HStack(spacing: 4) { Label("Size:").frame(width: 60); ComboBox(items: ["Body length 34 mm", "Body length 40 mm"], currentText: "Body length 40 mm").frame(width: 145) }.id("E1"); Callout(1) }
    HStack(spacing: 4) {
      VStack(alignment: .leading, spacing: 4) {
        HStack(spacing: 4) { Label("Shaft length:").frame(width: 76); LineEdit("24 mm").frame(width: 129) }
        HStack(spacing: 4) { Label("Width:").frame(width: 76); Image(systemName: "lock").font(.caption); Text("42.3 mm").foregroundStyle(.secondary) }
      }
      .id("E2")
      Callout(2)
    }
    HStack(spacing: 4) { Label("Insert as"); Callout(3) }
    VStack(alignment: .leading, spacing: 4) {
      SegmentedControl(items: ["Reference", "Part", "Footprint"], selection: "Footprint").frame(width: 236)
      Text("Footprint: cuts its holes into the part").font(.caption).foregroundStyle(.secondary)
      Text("it sits on · in the parts list, not exported").font(.caption).foregroundStyle(.secondary)
      PushButton("Insert")
    }
    .id("E3")
  }
} viewport: {
  ZStack(alignment: .topLeading) {
    VStack { Viewport(picture: "SCR-LIB-02/viewport.svg", cube: "shared/cube-iso.svg").id("E4") }.id("E5")
    At(x: 446, y: 196) { Popup(width: 344, edge: .blue) {
      HStack(spacing: 8) { Text("Fixed: flange on this face, shaft in this hole").bold(); Callout(6) }
      HStack(spacing: 8) { Text("Enter · Tab for next").foregroundStyle(.secondary) }
    }.id("E6") }
  }
} right: {
  Label("Properties")
  VBoxLayout(alignment: .leading, spacing: 10) {
    Text("The menu of the part's row or chip").font(.caption).foregroundStyle(.secondary)
    HStack(spacing: 6) { Toggle("Travel envelope", isOn: true).id("E9"); Callout(9) }
    Separator()
    HStack(spacing: 6) { Text("Holes in (not built yet)"); Callout(7) }
    VStack(alignment: .leading, spacing: 6) { CheckBox("Far end plate", checked: true); CheckBox("Carriage"); CheckBox("2040 V-slot rail") }.id("E7")
    Spacer()
  }
  .padding(6).frame(maxHeight: .infinity)
} history: {
  Step(label: "Rail"); Step(label: "Carriage"); Step(label: "Far end plate"); Step(label: "NEMA 17 · preview", state: "active")
  RollbackBar()
}
```

**States.**

- dragging over nothing: the part follows the pointer on the ground plane, or across the view where the ground is not in sight.
- matched: part and target light up in the same colour, with a line between them.
- nothing to cut: "Two holes miss the part"; amber, and Enter still works.
- reference: the part is grey and see-through with a lock icon.
- not joined: the part's row says "free".

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Size | list from the part's size table | the most used size in the space is preselected. |
| Settings | the part's open settings | "Length = rail_len"; locked ones are shown with a lock. |
| Insert as | Reference, Part, Footprint, and Insert | one line explains the choice and says whether the part is in the parts list and in exports: "Footprint: cuts its holes into the part it sits on · in the parts list, not exported"; Insert puts the part at the origin as a part of its own, one step of undo. |
| Snap marks | in the viewport | small frames on the part's connectors, and highlights on matching holes, axes and faces. |
| Ghost cut | Footprint only | red-tinted ghost of the material that will be removed, seen through the host, with the gap of each hole's fit and without a hole that is there already; it follows the drag, and stays after the drop until Enter or Esc. |
| Join proposal | chip beside the part after the drop | "Fixed: flange on this face, shaft in this hole · Enter · Tab for next". |
| Holes in | list of hosts | Footprint only; the touched body is ticked. Not built yet: the holes go into the body the part was dropped on. |
| Mode chip | on the part's row in the tree, at the right of its name | "Footprint", with "· free" when the part is not joined; a click on the chip, or Insert as in the row's menu, changes it, and each entry says whether the part is in the parts list and exported: "Reference · not in the parts list, not exported". |
| Travel envelope | switch in the chip's and the row's menu of a machine, on by default | shows the space in which the machine moves as a see-through box with dashed edges; amber, with "In the travel box: …" and the names, when bodies reach into it. |

</div>

**Entry and exit.**

- entry: dragging a card, or the picture of the details, from SCR-LIB-01 onto a face of the model, or beside it.
- after the drop a click moves the part, Enter accepts, Tab shows the next option, Shift+Tab the one before, Esc leaves the part where it is, and a second Esc removes it.
- changing the mode later adds or removes the cut and the parts-list entry.
- moving the part moves its cut.

### SCR-LIB-03 Sample gallery on the start screen { #scr-lib-03 }

**Kind:** — · **Use cases:** [UC-LIB-03](#uc-lib-03) · **Status:** draft

**Purpose.** The gallery is one part of the start screen. It shows whole projects to learn from.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/param"
@Screen(title: "HackCAD", id: "SCR-LIB-03", device: .wide)

MainWindow {
  MenuBar { Menu("File"); Menu("Edit").disabled(); Menu("View"); Menu("Insert").disabled(); Menu("Project").disabled(); Menu("Help") }
  VBoxLayout(alignment: .leading, spacing: 14) {
    VStack(alignment: .leading, spacing: 10) {
      HStack(spacing: 10) { Text("What are you making?").font(.title) }
      HStack(spacing: 18) {
        TypeCard(picture: "shared/type-wood.svg", name: "Woodworking", line: "Boards, joinery and cut lists, in inches")
        TypeCard(picture: "shared/type-print.svg", name: "3D print", line: "Walls, fits and print checks, in mm", selected: true)
        TypeCard(picture: "shared/type-elec.svg", name: "Electronics", line: "Boards, wiring and enclosures, in mm")
        TypeCard(picture: "shared/type-metal.svg", name: "Machining", line: "Cut, drilled and cast parts, in inches")
      }
    }
    
    HStack(spacing: 12) {
      Label("Project name"); LineEdit("phone stand").frame(width: 240).state(.focused)
      Spacer()
      HStack(spacing: 10) { Label("Units"); RadioButton("Millimetres", checked: true); RadioButton("Inches") }
      Spacer()
      HStack(spacing: 6) { Label("Add tool sets"); PushButton("✓ Motion", checked: true); PushButton("+ Electronics"); PushButton("+ CNC toolpaths"); PushButton("+ Casting") }
      Spacer()
      PushButton("Create", default: true).frame(width: 110)
    }
    Separator()
    HStack(alignment: .top, spacing: 24) {
      VStack(alignment: .leading, spacing: 8) {
        HStack(spacing: 8) { Text("Recent").font(.headline); Spacer(); PushButton("Open…") }
        VStack(spacing: 0) {
          RecentRow(picture: "shared/part-shelf.svg", name: "bookshelf", folder: "Documents/HackCAD", opened: "Today 14:05")
          RecentRow(picture: "shared/part-bin.svg", name: "drawer bins", folder: "Documents/HackCAD", opened: "Yesterday")
          RecentRow(picture: "shared/part-enclosure.svg", name: "night light case", folder: "Documents/HackCAD/lamps", opened: "12 Dec")
          RecentRow(picture: "shared/part-bracket.svg", name: "camera bracket", folder: "Desktop", opened: "9 Dec")
          RecentRow(picture: "shared/part-slider.svg", name: "camera slider", folder: "Documents/HackCAD", opened: "2 Dec")
          RecentRow(picture: "shared/part-toaster.svg", name: "flying toaster", folder: "Documents/HackCAD/toys", opened: "28 Nov")
          RecentRow(picture: "shared/part-box.svg", name: "battery box", folder: "Documents/HackCAD", opened: "21 Nov")
          Spacer()
        }
        .frame(width: 560, height: 420).background(.surface).border(.separator)
      }
      .frame(width: 560)
      VStack(alignment: .leading, spacing: 8) {
        HStack(spacing: 8) { Text("Templates").font(.headline) }
        HStack(spacing: 10) {
          PictureCard(picture: "shared/part-box.svg", name: "Box")
          PictureCard(picture: "shared/part-enclosure.svg", name: "Enclosure")
          PictureCard(picture: "shared/part-bracket.svg", name: "Bracket")
          PictureCard(picture: "shared/part-bin.svg", name: "Storage bin")
        }
        
        HStack(spacing: 10) {
          Text("Samples").font(.headline)
          SegmentedControl(items: ["All", "Woodworking", "3D print", "Electronics", "Machining"], selection: "All").frame(width: 415).id("E2"); Callout(2)
        }
        .padding(.top, 4)
        HStack(alignment: .top, spacing: 6) {
          VStack(alignment: .leading, spacing: 8) {
            HStack(spacing: 10) {
              SampleCard(picture: "shared/part-toaster.svg", name: "Flying toaster", owner: "Ana", type: "3D print", selected: true)
              SampleCard(picture: "shared/part-slider.svg", name: "Camera slider", owner: "HackCAD", type: "3D print")
              SampleCard(picture: "shared/part-bin.svg", name: "Gridfinity bins", owner: "HackCAD", type: "3D print")
            }
          }
          .id("E1")
          Callout(1)
        }
        HStack(alignment: .top, spacing: 10) {
          Image("shared/part-toaster.svg").resizable().frame(width: 106, height: 66)
          VStack(alignment: .leading, spacing: 3) {
            HStack(spacing: 8) { Text("Flying toaster").bold(); Spacer(); Callout(3) }
            Text("A toaster with wings that flap as it flies")
            Text("Ana").foregroundStyle(.secondary)
            Text("Print plates, pin map").foregroundStyle(.secondary)
            PushButton("Start from this", default: true)
          }
        }
        .padding(8).frame(width: 510).background(.surface).border(.blue).cornerRadius(4).id("E3")
      }
      .frame(width: 510)
      VStack(alignment: .leading, spacing: 8) {
        HStack(spacing: 8) { Text("New here?").font(.headline) }
        VStack(alignment: .leading, spacing: 8) {
          Image("shared/part-stand.svg").resizable().frame(width: 150, height: 96)
          Text("10-minute tutorial").bold()
          Text("Make a phone stand").foregroundStyle(.secondary)
          PushButton("Start")
        }
        .padding(10).frame(width: 218).background(.surface).border(.separator).cornerRadius(4)
      }
    }
    Spacer()
  }
  .padding(24).frame(maxHeight: .infinity)
}
```

**States.**

- no samples: "No samples yet · Publish a project from Project ▸ Publish as sample project".
- space library offline: the built-in samples and the member's own, with "Space samples are offline".

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Sample cards | samples of HackCAD, of the space and the member's own | picture (moving for a project with a motion study), title, owner, project type; for the space's admin, samples that wait for approval show "Waiting for approval". |
| Type filter | All, Woodworking, 3D print, Electronics, Machining | All by default; a row of buttons under the "Samples" heading. |
| Sample details | after a click on a card, under the cards | picture, title, description, owner, what is included, and "Start from this"; for the space's admin on a sample that waits, a reason, "Return" and "Approve". |

</div>

**Entry and exit.**

- "Start from this" creates a new, unsaved project; the sample stays as it is.
- with reduced motion switched on in the operating system, moving pictures stand still.

## UX requirements

### UXR-LIB-001 Sizes always name their source { #uxr-lib-001 }

A wrong hole pattern is noticed only after cutting. Naming the source is cheaper than a ruined panel.

| | Statement |
|---|---|
| C1 | Every library part MUST show where its dimensions come from before it is inserted. |
| C2 | The reminder to check the maker's datasheet MUST be visible on the details of every part that is bought or cut to length. |
| C3 | A part without a stated source MUST say "Source not stated" and MUST NOT look like a checked one. |
| V1 | A script opens the details of every built-in part and finds a source and the reminder. |

### UXR-LIB-002 The insert mode is always visible { #uxr-lib-002 }

Members could not tell why a part was missing from the parts list. The mode beside the name answers that where they look first.

| | Statement |
|---|---|
| C1 | Every inserted part MUST show its mode (Footprint, Part or Reference) on its tree row, after its name. |
| C2 | References MUST be drawn grey and see-through with a lock icon, in every workspace. |
| C3 | The explanation of a mode MUST say whether the part appears in the parts list and in exports. |
| V1 | The same part inserted in the three modes can be told apart in the tree and in a greyscale screenshot. |
