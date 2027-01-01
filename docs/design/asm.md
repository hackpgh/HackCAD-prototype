# Assembly workspace

## Use cases

### UC-ASM-01 Insert a part and join it { #uc-asm-01 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-ASM-01](#scr-asm-01), [DLG-ASM-01](#dlg-asm-01) | [FL-ASM-01](#fl-asm-01) |

**Serves.** [F-ASM-2](../definition/features/asm.md#f-asm-2-joints) · **Satisfies.** F-ASM-2.AC1, F-ASM-2.AC2, F-ASM-2.AC3, F-ASM-2.AC5

**Goal.** Seat a library part, or make a part move, without entering coordinates (SRC-15's UC-03).

**Preconditions.**

1. A project with at least one part is open.

**Trigger.** The member drags a part from the Library, or clicks Make it move on a part in Model.

**Main success scenario.**

1. The member drops a library part on a hole, a shaft or a flat face of a placed part (SCR-ASM-01); lighting up what matches while the part is still dragged is not built yet (#331).
2. On the drop, the most likely way to seat it is previewed, always as a fixed joint; the member presses Enter to accept.
3. For a moving joint, the member picks the type in the Joint panel (DLG-ASM-01), then the moving part and what it moves on.
4. The member types the limits, such as 0 and travel, and drags the part to test it.

**Alternatives and exceptions.**

- **2a** the suggestion is wrong → Tab shows the next one; after the last, the part stays where it was dropped.
- **3a** the two picks cannot form this joint → the panel says what the type needs, such as "A slider joint needs a straight edge, a flat face or something round" and more.
- **4a** the new joint contradicts another → both joints are named, nothing moves, and Remove this joint and Change to are offered.
- **4b** the lower limit is above the upper one → the fields are marked and the old limits stay in use.

**Postconditions and record.** The joint is listed under Joints with its type and limits.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-ASM-02 Build and check a large assembly { #uc-asm-02 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-ASM-01](#scr-asm-01), [SCR-ASM-02](#scr-asm-02) | [FL-ASM-02](#fl-asm-02) |

**Serves.** [F-ASM-1](../definition/features/asm.md#f-asm-1-instances-and-sub-assemblies), [F-ASM-3](../definition/features/asm.md#f-asm-3-explode-interference-bom-by-process-and-printed-bom) · **Satisfies.** F-ASM-1.AC1, F-ASM-1.AC2, F-ASM-1.AC3, F-ASM-1.AC4, F-ASM-3.AC1, F-ASM-3.AC2

**Goal.** Group parts, keep the view quick, and find clashes.

**Preconditions.**

1. The parts exist in the project or the library.

**Trigger.** The member clicks New sub-assembly in the Assembly workspace.

**Main success scenario.**

1. The member names the group Gantry and drags in the side plate twice, turning the second with Rotate copy (SCR-ASM-01).
2. The member joins the beam with Fixed joints and the whole group to the rails with one Slider.
3. The member folds the group; it is drawn in simplified form while other work goes on.
4. The member clicks Explode and drags the slider to see the build order (SCR-ASM-02).
5. The member clicks Interference and reads the overlaps and the tightest gap.

**Alternatives and exceptions.**

- **1a** the group would contain itself → "Gantry is already inside this group" and the drag is cancelled.
- **5a** parts overlap → each pair is listed with the volume, and clicking one shows the overlap in red with hatching.
- **5b** an overlap is a press fit → it is listed under Intended fits, not as a problem.

**Postconditions and record.** The sub-assembly is stored; interference results are shown with the time they were checked.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-ASM-03 Position whole parts with constraints { #uc-asm-03 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-ASM-01](#scr-asm-01), [SCR-ASM-04](#scr-asm-04) | [FL-ASM-03](#fl-asm-03) |

**Serves.** [F-ASM-4](../definition/features/asm.md#f-asm-4-part-positioning-constraints) · **Satisfies.** F-ASM-4.AC1, F-ASM-4.AC2, F-ASM-4.AC3, F-ASM-4.AC4, F-ASM-4.AC5

**Goal.** Line parts up with the case, and see what is still free.

**Preconditions.**

1. The parts are in an assembly or on a board.

**Trigger.** The member selects a part and clicks Position.

**Main success scenario.**

1. The panel offers the constraints that fit the selection (SCR-ASM-04); the member picks Centre on.
2. The member clicks the screen opening; the part moves to it and turns solid.
3. For four buttons, the member picks Equal spacing and types one value.
4. The status block reads "6 placed · 2 free"; the member drags a free part.

**Alternatives and exceptions.**

- **2a** the constraint contradicts another → the conflict card names both in words, and nothing moves.
- **4a** the part is only partly placed → it moves along its arrows only.
- **4b** the part is placed → it does not move, and the hint bar says what is holding it.

**Postconditions and record.** The constraints are stored with the parts and listed with each one.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-ASM-04 Print the bill of materials { #uc-asm-04 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-ASM-03](#scr-asm-03), [SCR-ASM-01](#scr-asm-01) | [FL-ASM-04](#fl-asm-04) |

**Serves.** [F-ASM-3](../definition/features/asm.md#f-asm-3-explode-interference-bom-by-process-and-printed-bom) · **Satisfies.** F-ASM-3.AC3, F-ASM-3.AC4, F-ASM-3.AC5

**Goal.** Leave with one page of what to print, cut and buy.

**Preconditions.**

1. Every part has a process.

**Trigger.** The member clicks Print BOM.

**Main success scenario.**

1. The list opens grouped by process with quantities and lengths (SCR-ASM-03).
2. The member checks the cut list and clicks Print.

**Alternatives and exceptions.**

- **1a** a part has no process → it is listed first under Not decided, with a chip to set it.
- **2a** the list is longer than a page → it continues with the group heading repeated, and the page count is shown.
- **1b** the member wants to find these parts in the model → Show in tree filters the tree to the group's process (SCR-ASM-01).

**Postconditions and record.** A printed page or PDF; the project is not changed.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

## Flows

### FL-ASM-01 A dropped part proposes a joint { #fl-asm-01 }

Use case [UC-ASM-01](#uc-asm-01) · screens [SCR-ASM-01](#scr-asm-01), [DLG-ASM-01](#dlg-asm-01)

**Flow chart.**

```mermaid
flowchart TD
  N1(["Part dropped"])
  N2{"Matching shaft, hole or face nearby?"}
  N3["Show the most likely way to seat the part, always as a fixed joint"]
  N4{"Enter, Tab or Escape?"}
  N5{"Footprint mode with missing holes? (not built yet, #331; until then → N9)"}
  N6{"Another suggestion left?"}
  N7(["Part stays where it was dropped, not joined"]):::done
  N8["Cut the missing holes into the host (not built yet, #331)"]
  N9(["Joint added"]):::done
  N1 --> N2
  N2 -- "yes" --> N3
  N2 -- "no" --> N7
  N3 --> N4
  N4 -- "Enter" --> N5
  N4 -- "Tab" --> N6
  N4 -- "Escape" --> N7
  N5 -- "yes" --> N8
  N5 -- "no" --> N9
  N6 -- "yes" --> N3
  N6 -- "no" --> N7
  N8 --> N9
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** Escape keeps the part. Undo removes the joint and any holes that were cut, in one step.

### FL-ASM-02 Build and check a large assembly { #fl-asm-02 }

Use case [UC-ASM-02](#uc-asm-02) · screens [SCR-ASM-01](#scr-asm-01), [SCR-ASM-02](#scr-asm-02)

**Flow chart.**

```mermaid
flowchart TD
  N1(["The member clicks New sub-assembly in the Assembly workspace"])
  N2["The member names the group Gantry and drags in the side plate twice, turning…"]
  N3{"the group would contain itself?"}
  N4["The member joins the beam with Fixed joints and the whole group to the rails…"]
  N5["The member folds the group; it is drawn in simplified form while other work…"]
  N6["The member clicks Explode and drags the slider to see the build order…"]
  N7["The member clicks Interference and reads the overlaps and the tightest gap"]
  N8{"parts overlap?"}
  N9{"an overlap is a press fit?"}
  N10(["The sub-assembly is stored; interference results are shown with the time they…"]):::done
  N11(["'Gantry is already inside this group' and the drag is cancelled"]):::done
  N12(["each pair is listed with the volume, and clicking one shows the overlap in…"]):::done
  N13(["it is listed under Intended fits, not as a problem"]):::done
  N1 --> N2
  N2 --> N3
  N3 -- "yes" --> N11
  N3 -- "no" --> N4
  N4 --> N5
  N5 --> N6
  N6 --> N7
  N7 --> N8
  N8 -- "yes" --> N12
  N8 -- "no" --> N9
  N9 -- "yes" --> N13
  N9 -- "no" --> N10
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** _Timing, concurrency, what happens when the app is closed mid-task._

### FL-ASM-03 Position whole parts with constraints { #fl-asm-03 }

Use case [UC-ASM-03](#uc-asm-03) · screens [SCR-ASM-01](#scr-asm-01), [SCR-ASM-04](#scr-asm-04)

**Flow chart.**

```mermaid
flowchart TD
  N1(["The member selects a part and clicks Position"])
  N2["The panel offers the constraints that fit the selection (SCR-ASM-04); the…"]
  N3["The member clicks the screen opening; the part moves to it and turns solid"]
  N4{"the constraint contradicts another?"}
  N5["For four buttons, the member picks Equal spacing and types one value"]
  N6["The status block reads '6 placed · 2 free'; the member drags a free part"]
  N7{"the part is only partly placed?"}
  N8{"the part is placed?"}
  N9(["The constraints are stored with the parts and listed with each one"]):::done
  N10(["the conflict card names both in words, and nothing moves"]):::done
  N11(["it moves along its arrows only"]):::done
  N12(["it does not move, and the hint bar says what is holding it"]):::done
  N1 --> N2
  N2 --> N3
  N3 --> N4
  N4 -- "yes" --> N10
  N4 -- "no" --> N5
  N5 --> N6
  N6 --> N7
  N7 -- "yes" --> N11
  N7 -- "no" --> N8
  N8 -- "yes" --> N12
  N8 -- "no" --> N9
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** _Timing, concurrency, what happens when the app is closed mid-task._

### FL-ASM-04 Print the bill of materials { #fl-asm-04 }

Use case [UC-ASM-04](#uc-asm-04) · screens [SCR-ASM-03](#scr-asm-03), [SCR-ASM-01](#scr-asm-01)

**Flow chart.**

```mermaid
flowchart TD
  N1(["The member clicks Print BOM"])
  N2["The list opens grouped by process with quantities and lengths (SCR-ASM-03)"]
  N3{"a part has no process?"}
  N4{"the member wants to find these parts in the model?"}
  N5["The member checks the cut list and clicks Print"]
  N6{"the list is longer than a page?"}
  N7(["A printed page or PDF; the project is not changed"]):::done
  N8(["it is listed first under Not decided, with a chip to set it"]):::done
  N9(["Show in tree filters the tree to the group's process (SCR-ASM-01)"]):::done
  N10(["it continues with the group heading repeated, and the page count is shown"]):::done
  N1 --> N2
  N2 --> N3
  N3 -- "yes" --> N8
  N3 -- "no" --> N4
  N4 -- "yes" --> N9
  N4 -- "no" --> N5
  N5 --> N6
  N6 -- "yes" --> N10
  N6 -- "no" --> N7
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** _Timing, concurrency, what happens when the app is closed mid-task._

## Screens

### DLG-ASM-01 Joint { #dlg-asm-01 }

**Kind:** Panel · **Use cases:** [UC-ASM-01](#uc-asm-01) · **Status:** draft

**Purpose.** Says how one part may move against another, in everyday words. A whole part can be one of the two picks; a fixed joint takes two. The joint is then in the Joints list of the workspace; it is no step of History, which has the steps that shape the parts.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/motion"
@Screen(title: "camera slider — HackCAD", id: "DLG-ASM-01", device: .fit, chrome: "none")

VStack(alignment: .leading, spacing: 14) {
  Titled(title: "camera slider") {
    AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], tab: "Assembly", type: "3D print", units: "mm · 0.01", selected: "Carriage", hint: "Enter adds the joint · Esc removes the preview") tools: {
      AssemblyTools(on: "Joint")
    } left: {
      Label("Assembly tree")
      TreeWidget {
        TreeWidgetItem("Rail") { ProcessChip(process: "cut") }
        TreeWidgetItem("End plate × 2") { ProcessChip(process: "print") }
        TreeWidgetItem("Carriage") { ProcessChip(process: "print", on: true) }.selected()
        TreeWidgetItem("V-wheel kit × 4") { ProcessChip(process: "bought") }
        TreeWidgetItem("NEMA 17") { ProcessChip(process: "bought") }
      }
      .frame(maxHeight: .infinity)
      Label("Joints of the assembly")
      VStack(alignment: .leading, spacing: 2) {
        JointRow(mark: "fixed", name: "End plate on Rail", detail: "Fixed", auto: true)
        JointRow(mark: "fixed", name: "NEMA 17 on End plate", detail: "Fixed")
        JointRow(mark: "revolute", name: "V-wheel kit on Carriage", detail: "Revolute · No limit")
      }
      .padding(4).frame(maxWidth: .infinity).background(.surface).border(.separator)
    } viewport: {
      Viewport(picture: "DLG-ASM-01/viewport.svg", cube: "shared/cube-iso.svg")
    } right: {
      VBoxLayout(alignment: .leading, spacing: 9) {
        HStack(spacing: 8) { Text("Joint").bold(); Spacer(); Text("Type"); Callout(1) }
        VStack(spacing: 1) {
          TypeRow(mark: "fixed", name: "Fixed", line: "holds the part still")
          TypeRow(mark: "slider", name: "Slider", line: "moves along one line, like a drawer", on: true)
          TypeRow(mark: "revolute", name: "Revolute", line: "turns around one axis, like a hinge")
          TypeRow(mark: "cylindrical", name: "Cylindrical", line: "slides and turns on one axis")
          TypeRow(mark: "planar", name: "Planar", line: "moves across a flat face")
          TypeRow(mark: "ball", name: "Ball", line: "turns any way about a point")
        }
        .padding(3).background(.surface).border(.separator).id("E1")
        HStack(spacing: 6) { Label("Moving part").frame(width: 74); PushButton("Carriage · straight edge").frame(maxWidth: .infinity).id("E2"); Callout(2) }
        HStack(spacing: 6) { Label("Moves on").frame(width: 74); PushButton("Rail · straight edge").frame(maxWidth: .infinity).id("E3"); Callout(3) }
        HStack(spacing: 6) {
          VStack(alignment: .leading, spacing: 4) { CheckBox("Bring them together", checked: true); CheckBox("Other way round") }.id("E7")
          Callout(7)
        }
        HStack(spacing: 8) { Text("Limits"); Callout(4) }
        VStack(spacing: 6) {
          HStack(spacing: 6) { Label("Lowest").frame(width: 74); LineEdit("0 mm").frame(width: 100); Spacer() }
          HStack(spacing: 6) { Label("Highest").frame(width: 74); LineEdit("=travel").state(.focused).frame(width: 100); Text("500 mm").foregroundStyle(.secondary); Spacer() }
        }
        .frame(width: 256)
        .id("E4")
        Spacer()
        PanelEnd()
      }
      .padding(6).frame(maxHeight: .infinity)
    } history: {
      Step(label: "Rail"); Step(label: "End plates"); Step(label: "Carriage"); Step(label: "V-wheels"); RollbackBar()
    }
  }
  HStack(alignment: .top, spacing: 16) {
    OtherState(when: "Several parts selected: three drawers", width: 380) {
      HStack(spacing: 8) { Label("Moving part").frame(width: 74); PushButton("Drawer 1 · straight edge").frame(maxWidth: .infinity) }
      HStack(spacing: 8) { Label("Highest").frame(width: 74); LineEdit("=slide.travel").frame(maxWidth: .infinity); Text("22 in").foregroundStyle(.secondary) }
      Text("Also chosen: Drawer 2, Drawer 3").foregroundStyle(.secondary)
      HStack(spacing: 8) { PushButton("Same as first").id("E5"); Callout(5); Spacer() }
    }
    OtherState(when: "The joint contradicts another", width: 460) {
     HStack(spacing: 8) {
      VStack(alignment: .leading, spacing: 8) {
        HStack(spacing: 8) { Text("⚠").font(.title3).foregroundStyle(.red); Text("This slider and Fixed: Carriage on Rail contradict each other, so nothing was moved.").bold() }
        HStack(spacing: 8) { PushButton("Remove this joint"); PushButton("Change Fixed") }
      }
      .padding(8).border(.red, width: 2).cornerRadius(4).id("E6")
      Callout(6)
     }
    }
  }
}
.padding(4)
```

**States.**

- state picking: one part picked → "Now click what it moves on"
- state preview: both picked → the part sways through a tenth of its range once, or shows an arrow with reduced motion
- state contradiction: no solution → E6; the part stays where it was
- state wrong picks: what was picked cannot form this type, or both picks are on one part → the reason, such as what a joint of this type needs, or that a part cannot be joined to itself; nothing is added

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Type | - | Fixed, Slider, Revolute, Cylindrical, Planar and Ball, each with a small picture and one line, such as "Slider" with "moves along one line, like a drawer" |
| Moving part | button | What was picked, such as "Carriage · straight edge", or "Click it in the view"; a click on it picks anew; filled in already when opened from Make it move |
| Moves on | button | The part that stays still, with the edge or face that was found, or "Nothing yet" |
| Limits | number fields | Lowest and highest, in length or degrees; =travel is accepted, as are values of the part such as slide.travel; empty says "No limit"; a type with several free movements has the two fields for each: Travel, Along, Across, Tilt sideways, Tilt forward, Turn |
| Same as first | several selected parts | Copies type and limits to the other selected parts, which "Also chosen" names |
| Contradiction card | solver | "This slider and Fixed: Carriage on Rail contradict each other, so nothing was moved.", with Remove this joint and Change Fixed |
| How they meet | check boxes | "Bring them together" moves the part so that both picks lie together, on by itself when both are edges, both flat faces or both corners; "Other way round" turns the part to the opposite side |

</div>

**Entry and exit.**

- entry: Joint (M), Make it move, or double-click a joint to edit it
- Enter or OK adds the joint; Escape removes the preview

### SCR-ASM-01 Assembly workspace { #scr-asm-01 }

**Kind:** Workspace · **Use cases:** [UC-ASM-01](#uc-asm-01), [UC-ASM-02](#uc-asm-02), [UC-ASM-03](#uc-asm-03), [UC-ASM-04](#uc-asm-04) · **Status:** draft

**Purpose.**

Where parts are put together, joined, moved and checked.

Placing, grouping, moving, positioning, the joints, their links, Make it move, the exploded view, the check for interference, the bill of materials and the filters are built; motion studies come with their own issue. A part goes to the right of what is there and can then be dragged over the ground, nudged or given a position. A drag out of the tree or the library does not place a part yet: Insert has all parts and sub-assemblies of the project in its list, and Insert in the library places a part here while this workspace is shown. A part of the library can be dropped on a placed part: what fits there is shown, and Enter joins the two. What is chosen always belongs to one sub-assembly, so that it can move and be grouped together.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/motion"
@Screen(title: "cast side plate — HackCAD", id: "SCR-ASM-01", device: .fit, chrome: "none")

VStack(alignment: .leading, spacing: 14) {
  Titled(title: "cast side plate") {
    AppWindow(tab: "Assembly", type: "Machining", units: "mm · 0.01", selected: "NEMA 17", hint: "In the hole · Enter to accept · Tab for next (1 of 4) · Esc leaves it where it was dropped") tools: {
      HStack(spacing: 4) { AssemblyTools(on: "Insert") }.id("E1"); Callout(1)
    } left: {
      HBoxLayout { Callout(6); Label("Show") ; Spacer(); Label("Showing 12 of 31").foregroundStyle(.secondary) }
      VStack(alignment: .leading, spacing: 4) {
        HStack(spacing: 4) { PushButton("bought", checked: true); PushButton("CNC", checked: true); PushButton("cut"); PushButton("cast") }
      }
      .id("E6")
      HBoxLayout { Callout(2); Label("Assembly tree") }
      TreeWidget {
        TreeWidgetItem("Gantry · 24 parts", hasChildren: true)
        TreeWidgetItem("Y rail × 2") { ProcessChip(process: "bought") }
        TreeWidgetItem("Lead screw × 2") { ProcessChip(process: "bought") }
        TreeWidgetItem("Motor bracket × 2") { ProcessChip(process: "CNC") }
        TreeWidgetItem("NEMA 17") { ProcessChip(process: "bought") }
      }
      .id("E2").frame(maxHeight: .infinity)
      HBoxLayout { Callout(3); Label("Joints of the assembly") }
      VStack(alignment: .leading, spacing: 2) {
        JointRow(mark: "slider", name: "Gantry on Y rail", detail: "Slider · 0 to 300 mm")
        JointRow(mark: "fixed", name: "Motor bracket on Y rail", detail: "Fixed", auto: true)
        JointRow(mark: "fixed", name: "NEMA 17 on Motor bracket", detail: "Fixed")
      }
      .padding(4).frame(maxWidth: .infinity).background(.surface).border(.separator).id("E3")
    } viewport: {
      ZStack(alignment: .bottomTrailing) {
        ZStack { ZStack { Viewport(picture: "SCR-ASM-01/viewport.svg", cube: "shared/cube-iso.svg") }.id("E4") }.id("E5")
        HStack(spacing: 6) {
          Callout(8)
          VStack(alignment: .leading, spacing: 3) {
            Text("6 placed · 1 partly placed · 2 free").bold().id("E8")
            Text("Simplified: Gantry").foregroundStyle(.secondary)
          }
          .padding(8).background(.surface).border(.separator).cornerRadius(4)
        }
        .padding(12)
      }
    } right: {
      Label("Properties")
      VBoxLayout(spacing: 10) {
        HStack { Text("NEMA 17").bold(); Spacer(); ProcessChip(process: "bought") }
        FormLayout {
          FormRow("Insert as:") { ComboBox(items: ["Reference", "Part", "Footprint"], currentText: "Footprint") }
        }
        Text("Footprint: cuts its holes into the part it sits on").foregroundStyle(.secondary)
        Spacer()
        PanelEnd()
      }
      .padding(6).frame(maxHeight: .infinity)
    } history: {
      Step(label: "Y rails"); Step(label: "Gantry"); Step(label: "NEMA 17 · preview", state: "active"); RollbackBar()
    }
  }
  OtherState(when: "In the Model workspace, with a part selected", width: 420) {
    HStack(spacing: 10) {
      Text("Side plate").bold(); ProcessChip(process: "cast"); Spacer()
      PushButton("Make it move").id("E7"); Callout(7)
    }
  }
  OtherState(when: "With a placed part chosen; Open and Dissolve are for a chosen sub-assembly", width: 420) {
    VStack(alignment: .leading, spacing: 10) {
      HStack(spacing: 4) { ToolButton("Open"); ToolButton("Dissolve"); ToolButton("Export assembly") }
      HBoxLayout { Callout(9); Label("Properties") }
      FormLayout {
        FormRow("Name") { LineEdit("Y rail") }
        FormRow("Made from") { Text("Y rail") }
        FormRow("Position X") { LineEdit("0.00 mm") }
        FormRow("Position Y") { LineEdit("-40.00 mm") }
        FormRow("Position Z") { LineEdit("0.00 mm") }
        FormRow("Turn about X") { LineEdit("0°") }
        FormRow("Turn about Y") { LineEdit("0°") }
        FormRow("Turn about Z") { LineEdit("90°") }
        FormRow("Placed as") { ComboBox(items: ["Part", "Reference"], currentText: "Part") }
        CheckBox("Show in the view", checked: true)
        CheckBox("Stays still")
      }
      .id("E9")
    }
  }
  OtherState(when: "A part whose source is gone", width: 420) {
    FormLayout {
      FormRow("Made from") { Text("Missing") }
      FormRow("Use another part") { ComboBox(items: ["Choose…"], currentText: "Choose…") }
    }
  }
}
.padding(4)
```

**States.**

- state empty: nothing is placed → "Nothing is placed yet · Choose Insert to place a part, or insert one from the library"
- state simplified: folded groups are drawn simply → the status block says "Simplified: Gantry"
- state missing source: an instance's source cannot be found → dashed outline, a triangle with its name, "1 missing" in the status block, and Use another part in the properties

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Assembly toolbar | fixed | Insert, New sub-assembly, Open, Dissolve, Export assembly, Joint, Position, Links, Explode, Interference, Print BOM; later also Motion |
| Assembly tree | instances | Parts and sub-assemblies with process chip and quantity; folded groups show "Gantry · 24 parts" |
| Joints list | joints and links | Under the tree while there are joints, "Joints of the assembly": type mark, the two part names and limits; "added automatically" on joints made for touching parts, "not needed" on one that others make up for, "cannot be held" on one that does not fit any longer; links stand under them with their kind and ratio, "incomplete" on one that has lost a joint; double-click changes one, Delete takes it away. Above them a warning for each lift mechanism whose result is not green, with its name, the result and the range, "Too light · range 14 to 22 lb"; a click opens DLG-MOTION-06 |
| Folded group | sub-assembly | Drawn as a simplified shape while another part is being edited |
| Joint suggestion | connectors | A part dropped from the library is shown in place with "Enter to accept · Tab for next (1 of 4)"; Esc leaves it where it was dropped; what is offered is always a fixed joint |
| Process filter | chips | "Show" and a chip for each process that a placed part has, above the tree; several can be on, and "Showing 12 of 31" appears beside them while one is; a sub-assembly with such parts is unfolded in the tree and says "Frame · 6 of 6 parts"; the view and the choice stay as they are |
| Make it move | selected part in Model | Button in the part's menu and properties; places the parts that are not placed yet and opens this workspace with the Joint panel and the part already picked |
| Placement count | part constraints | In the status block: "6 placed · 2 free", with "1 partly placed" between them while there is one; what there is none of is left out. How the parts are marked is on SCR-ASM-04 |
| Properties of a placed part | the chosen instance | Name, "Made from", "Position X", "Position Y", "Position Z", "Turn about X", "Turn about Y", "Turn about Z", "Placed as" with Part and Reference, "Show in the view", "Stays still" |

</div>

**Entry and exit.**

- entry: the Assembly tab (Ctrl/Cmd+2), or Make it move in Model
- Dragging a part moves it only as its joints and positioning constraints allow; a part held by a fixed joint moves the whole fixed group
- M opens the Joint panel; Escape leaves it
- Double-clicking a sub-assembly, in the view or in the tree, opens it in place, with the rest dimmed; Esc closes it

### SCR-ASM-02 Explode and interference { #scr-asm-02 }

**Kind:** Panel · **Use cases:** [UC-ASM-02](#uc-asm-02) · **Status:** draft

**Purpose.** Answers two questions: in what order does it go together, and does anything hit?

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/motion"
@Screen(title: "retro handheld — HackCAD", id: "SCR-ASM-02", device: .wide)

AppWindow(tab: "Assembly", type: "Electronics", units: "mm · 0.01", selected: "1 overlap", hint: "Space switches between assembled and exploded") tools: {
  AssemblyTools(on: "Explode")
} left: {
  Label("Assembly tree")
  TreeWidget {
    TreeWidgetItem("Back shell") { ProcessChip(process: "print") }
    TreeWidgetItem("LiPo") { ProcessChip(process: "bought", on: true) }.selected()
    TreeWidgetItem("Controller board") { ProcessChip(process: "CNC", on: true) }.selected()
    TreeWidgetItem("Display 5 in") { ProcessChip(process: "bought") }
    TreeWidgetItem("Front shell") { ProcessChip(process: "print") }
    TreeWidgetItem("D-pad cap") { ProcessChip(process: "print") }
    TreeWidgetItem("Button cap × 4") { ProcessChip(process: "print") }
  }
  .frame(maxHeight: .infinity)
  Label("Joints")
  VStack(alignment: .leading, spacing: 2) {
    JointRow(mark: "fixed", name: "Front shell to Back shell", detail: "Fixed")
    JointRow(mark: "slider", name: "Button cap on Front shell", detail: "Slider · 0 to 0.6 mm")
    JointRow(mark: "fixed", name: "Display to Front shell", detail: "Fixed", auto: true)
  }
  .padding(4).frame(maxWidth: .infinity).background(.surface).border(.separator)
} viewport: {
  Viewport(picture: "SCR-ASM-02/viewport.svg", cube: "shared/cube-iso.svg")
} right: {
  VBoxLayout(alignment: .leading, spacing: 9) {
    HStack(spacing: 8) { Text("Explode").bold(); Callout(1) }
    VStack(spacing: 2) {
      Slider(value: 75, maximum: 100)
      HStack { Text("Assembled").font(.caption); Spacer(); Text("Exploded").font(.caption) }
      PushButton("▶ Play")
    }
    .frame(width: 250).id("E1")
    HStack(spacing: 8) { Text("Build order"); Callout(2) }
    ListWidget {
      ListWidgetItem("1  Back shell"); ListWidgetItem("2  LiPo"); ListWidgetItem("3  Controller board"); ListWidgetItem("4  Display 5 in").selected(); ListWidgetItem("5  Front shell"); ListWidgetItem("6  D-pad cap"); ListWidgetItem("7  Button cap × 4")
    }
    .id("E2")
    Separator()
    Text("Interference").bold()
    HStack(spacing: 6) { Label("Positions"); ComboBox(items: ["As shown", "All open", "All closed"], currentText: "As shown").frame(width: 130).id("E7"); Callout(7) }
    HStack(spacing: 6) { CheckBox("Include reference parts", checked: true).id("E3"); Callout(3) }
    PushButton("Check 9 bodies")
    Text("9 bodies checked. 1 overlap.").foregroundStyle(.red)
    VStack(alignment: .leading, spacing: 4) {
      HStack(spacing: 8) { Text("⚠ Overlaps").bold().foregroundStyle(.red); Callout(4) }
      HStack { Text("LiPo and Controller board"); Spacer(); Text("3.2 mm³").bold() }.padding(6).frame(width: 256).border(.red, width: 2).cornerRadius(3).id("E4")
    }
    VStack(alignment: .leading, spacing: 4) {
      HStack(spacing: 8) { Text("Intended fits").bold(); Callout(5) }
      HStack { Text("Display 5 in and Front shell"); Spacer(); Text("Press fit") }.padding(6).frame(width: 256).border(.separator).cornerRadius(3).id("E5")
    }
    VStack(alignment: .leading, spacing: 4) {
      HStack(spacing: 8) { Text("Tightest gap").bold(); Callout(6) }
      Text("0.2 mm · Front shell to Back shell").id("E6")
    }
    Spacer()
  }
  .padding(6).frame(maxHeight: .infinity)
} history: {
  Step(label: "Shells"); Step(label: "Controller board"); Step(label: "Display"); Step(label: "Caps"); Step(label: "Joints"); RollbackBar()
}
```

**States.**

- state not checked: → the button says how many bodies it looks at, "Check 9 bodies"; while nothing is placed it checks the parts as they stand in Model, and says so
- state clean: → "9 bodies checked. 0 overlaps." with a check mark
- state overlaps: → E4 with a red triangle
- state out of date: a part, a joint or a fit changed → "Moved since this check" above the old result
- state checking: → "Checking… You can go on working." and the button is "Stop"
- state incomplete: a body could not be checked, or a joint did not reach its end → "Not checked:" with each name and why, or "Did not reach the end of its joint: Drawer"; the check mark is left out

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Explode slider | joints | From "Assembled" to "Exploded", and a button that plays it; parts leave along their joint directions, last-joined first |
| Build order | joints | Numbered list that follows the slider; a step is dragged to another place, or moved with Alt and an arrow key; a part that nothing lets out has a warning |
| Include reference parts | - | "Include reference parts", on by default, so that travel envelopes and cameras count |
| Overlaps | check result | Pairs with the size of the overlap; the largest first, 60 at most and "and 12 more"; click to zoom to it, with the overlap drawn red and hatched; left out while there are none |
| Intended fits | fits on features, threads, library parts | Press fits, screws in their threads, inserts in their holes and screws of pocket-hole joints, listed apart, each with what it is, such as "Press fit" |
| Tightest gap | check result | The two bodies with the least room between them that do not touch: "0.2 mm · Front shell to Back shell" |
| Positions | joints | "Positions" with As shown, All open, or All closed; for the last two the parts are drawn where the check had them while a result is looked at |

</div>

**Entry and exit.**

- entry: Explode or Interference in the toolbar of Assembly, one panel for both; Interference puts the keyboard on the button of the check
- While Explode is open, Space switches between assembled and exploded, the left and right arrows go a step, and Esc closes it with the parts together and the view as it was
- While the panel is open parts can be chosen, but not moved

### SCR-ASM-03 Bill of materials { #scr-asm-03 }

**Kind:** Preview · **Use cases:** [UC-ASM-04](#uc-asm-04) · **Status:** draft

**Purpose.** One page to take to the shop.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/motion"
@Screen(title: "Bill of materials", id: "SCR-ASM-03", device: .fit, chrome: "windows", window: "dialog")

struct BomGroup: View {
  var process: String
  var name: String
  var rows: [Any]
  var body: some View {
    VStack(alignment: .leading, spacing: 4) {
      HStack(spacing: 8) { Text(name).font(.headline); ProcessChip(process: process) }
      TableWidget(columns: ["Qty", "Name", "Size", "Material", "Supplier part"], rows: rows).frame(maxWidth: .infinity)
    }
    .frame(maxWidth: .infinity)
  }
}

VBoxLayout(spacing: 12) {
  VStack(alignment: .leading, spacing: 14) {
    HStack { Text("camera slider").font(.title2); Spacer(); Text("Prints on 1 page").foregroundStyle(.secondary) }
    HStack(alignment: .top, spacing: 8) {
      VStack(alignment: .leading, spacing: 14) {
        VStack(alignment: .leading, spacing: 4) {
          HStack(spacing: 8) { Text("Print").font(.headline); ProcessChip(process: "print"); Callout(1); Spacer(); Text("Rows").foregroundStyle(.secondary); Callout(2) }
          TableWidget(columns: ["Qty", "Name", "Size", "Material", "Supplier part"], rows: [
            [2, "End plate", "124 × 78 × 8 mm", "PETG", ""], [1, "Carriage", "128 × 110 × 6 mm", "PETG", ""],
            [1, "Pan gear 60T", "Ø62 × 8 mm", "PLA", ""], [1, "Pinion 20T", "Ø22 × 8 mm", "PLA", ""]]).frame(maxWidth: .infinity).id("E2")
        }
        .frame(maxWidth: .infinity)
        HStack(alignment: .top, spacing: 16) {
          VStack(alignment: .leading, spacing: 4) {
            HStack(spacing: 8) { Text("Cut").font(.headline); ProcessChip(process: "cut") }
            TableWidget(columns: ["Qty", "Name", "Cut length", "Material"], rows: [[1, "Rail 2040", "600 mm", "Aluminium"]])
          }
          .frame(maxWidth: .infinity)
          VStack(alignment: .leading, spacing: 4) {
            HStack(spacing: 8) { Text("Cut list").font(.headline); Callout(3) }
            TableWidget(columns: ["Stock", "Length", "Pieces"], rows: [["2040 V-slot extrusion", "600 mm", 1]]).id("E3")
          }
          .frame(width: 330)
        }
        BomGroup(process: "bought", name: "Buy", rows: [
          [2, "NEMA 17", "42 × 42 × 34 mm", "", "NEMA 17 stepper"], [4, "V-wheel kit", "M5 bolt", "", "V-wheel kit"],
          [1, "GT2 pulley 20T", "5 mm bore", "", "GT2 pulley 20T"], [1, "Bearing", "8 × 22 × 7 mm", "", "608"], [2, "TMC2209 driver", "Stepstick carrier", "", "TMC2209"]])
      }
      .id("E1").frame(maxWidth: .infinity)
    }
    VStack(alignment: .leading, spacing: 4) {
      HStack(spacing: 8) { Text("Cables and belts").font(.headline); Callout(4) }
      TableWidget(columns: ["Qty", "Name", "Length to buy", "Spare included"], rows: [[1, "GT2 belt 6 mm, open", "1,450 mm", "5%"], [4, "Red wire", "1,210 mm", "10%"], [1, "Motor cable", "1,050 mm", "10%"], [1, "Cable chain for Carriage on Rail, 36 links", "360 mm", ""]]).frame(maxWidth: .infinity).id("E4")
    }
    .frame(maxWidth: .infinity)
  }
  .padding(22).frame(width: 860).background(.surface).border(.separator)
  HStack(spacing: 8) {
    Label("Paper"); RadioButton("Letter", checked: true); RadioButton("A4")
    Spacer()
    HStack(spacing: 8) { PushButton("Print", default: true); PushButton("PDF"); PushButton("CSV") }.id("E5"); Callout(5)
  }
}
.padding(14).frame(width: 890)
```

**States.**

- state empty: no parts to make or buy → "Reference parts are never listed. Add a part to make or buy."; Print, PDF and CSV are off
- state left out: a drawn part is not placed while others are, or a part has no shape now → a line below the lists, on paper too: "Not counted, as it is not placed in the assembly: Knob"
- state wires: some wires have no length, or a part with wires is placed more than once → a line below the lists, on paper too: "Wires without a length, as a pin is not in the model: 2" and "Placed more than once, with wires counted for one: Lamp"
- state late: the project changed → the old list stays until the new one is there, and Print, PDF and CSV are off until then

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Groups | processes | Print, Cut, Laser, CNC, Cast and Buy, each with its word and a chip; empty groups are left out |
| Rows | parts and library data | "Qty", "Name", size or cut length, "Material" and, where a part has one, the supplier part; equal parts are added through all sub-assemblies |
| Cut list | stock parts | "Cut list" beside the Cut group: stock, length in project units and pieces |
| Cables and belts | belts of the library, wires, cables and cable chains of the wiring list | "Cables and belts" with the length to buy and the spare that is included; wires are one line for each colour, such as "Red wire" with how many, and "Not known" when none of them has a length; a cable and a cable chain are a line each, by name |
| Print, PDF, CSV | - | "Print", "PDF" and "CSV", and at the left "Letter" or "A4"; at the top right is on how many pages it prints |

</div>

**Entry and exit.**

- entry: Print BOM in the toolbar of Assembly; the list follows the project while it is open

### SCR-ASM-04 Position panel { #scr-asm-04 }

**Kind:** Panel · **Use cases:** [UC-ASM-03](#uc-asm-03) · **Status:** draft

**Purpose.**

Positions whole parts with the words members know from sketches.

The panel is open in the properties while the view and the tree stay in use. A constraint is not a step of the History: it is made, changed and deleted in the list of the panel, and each of these is one step of undo. While a constraint is made the parts stand in the view as they would stand with it.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/motion"
@Screen(title: "retro handheld — HackCAD", id: "SCR-ASM-04", device: .fit, chrome: "none")

struct ConstraintRow: View {
  var line: String
  var body: some View {
    VStack(alignment: .leading, spacing: 4) {
      Text(line)
      HStack(spacing: 4) { PushButton("Edit"); PushButton("Turn off"); PushButton("Delete") }
    }
    .padding(6).frame(width: 256, alignment: .leading).background(.surface).border(.separator).cornerRadius(3)
  }
}

// One thing that was picked, with the cross that takes it away.
struct Pick: View {
  var name: String
  var body: some View {
    HStack(spacing: 4) { Text(name); Spacer(); Text("×") }
  }
}

VStack(alignment: .leading, spacing: 14) {
  Titled(title: "retro handheld") {
    AppWindow(tab: "Assembly", type: "Electronics", units: "mm · 0.01", selected: "Display", hint: "Choose which constraint stays · Esc goes back") tools: {
      AssemblyTools(on: "Position")
    } left: {
      Label("Assembly tree")
      TreeWidget {
        TreeWidgetItem("Front shell") { ProcessChip(process: "print") }
        TreeWidgetItem("Display") { ProcessChip(process: "bought", on: true) }.selected()
        TreeWidgetItem("D-pad") { ProcessChip(process: "print") }
        TreeWidgetItem("Button cap × 4") { ProcessChip(process: "print") }
        TreeWidgetItem("Pi Zero · free") { ProcessChip(process: "bought") }
        TreeWidgetItem("LiPo · free") { ProcessChip(process: "bought") }
      }
      .frame(maxHeight: .infinity)
    } viewport: {
      ZStack(alignment: .bottomTrailing) {
        ZStack(alignment: .topLeading) {
          ZStack { Viewport(picture: "SCR-ASM-04/viewport.svg") }.id("E6")
          HStack(alignment: .top, spacing: 6) {
            Callout(5)
            VStack(alignment: .leading, spacing: 7) {
              Text("These rules disagree").bold().foregroundStyle(.red)
              Text("“Display is 12 mm from the left edge of Front shell” and “Display is centred on Screen window” contradict each other, so nothing was moved.")
              PushButton("Keep 12 · removes: Display is centred on Screen window")
              PushButton("Remove another rule instead")
              PushButton("Keep 10 mm")
              PushButton("Show (10 mm), don't enforce it")
            }
            .padding(8).frame(width: 370, alignment: .leading).background(.surface).border(.red, width: 2).cornerRadius(4).id("E5")
          }
          .padding(.leading, 410).padding(.top, 12)
        }
        HStack(spacing: 6) { Callout(6); Text("6 placed · 1 partly placed · 2 free").bold().padding(8).background(.surface).border(.separator).cornerRadius(4) }.padding(12)
      }
    } right: {
      VBoxLayout(alignment: .leading, spacing: 10) {
        HStack(spacing: 8) { Text("Position · Display").bold(); Callout(1) }
        VStack(spacing: 4) { Pick(name: "the left edge of Display"); Pick(name: "the left edge of Front shell") }
        HStack(spacing: 5) { PushButton("Distance", checked: true) }.id("E1")
        VStack(alignment: .leading, spacing: 6) {
          HStack(spacing: 5) { PushButton("Straight", checked: true); PushButton("Across"); PushButton("Up and down") }
          HStack(spacing: 8) { Label("Distance"); LineEdit("12").state(.focused).frame(width: 110); Callout(2) }
        }
        .id("E2")
        HStack(spacing: 8) { Text("Constraints").bold(); Callout(3) }
        VStack(spacing: 6) {
          ConstraintRow(line: "Display is centred on Screen window")
          ConstraintRow(line: "Display is 10 mm from the left edge of Front shell")
        }
        .id("E3")
        HStack(spacing: 8) { Text("✓ Placed").bold().foregroundStyle(.green).id("E4"); Callout(4) }
        Spacer()
        HStack { Spacer(); PushButton("Cancel"); PushButton("Change") }
      }
      .padding(6).frame(maxHeight: .infinity)
    } history: {
      Step(label: "Front shell"); Step(label: "Sketch 1"); Step(label: "Screen window"); RollbackBar()
    }
  }
  HStack(alignment: .top, spacing: 14) {
    OtherState(when: "Nothing selected", width: 290) {
      Text("Position").bold()
      Text("Select a part to position").foregroundStyle(.secondary)
    }
    OtherState(when: "One part selected, with Show all", width: 420) {
      Text("Position · Display").bold()
      Pick(name: "Display")
      HStack(spacing: 5) { PushButton("Centre on").disabled(); PushButton("Concentric").disabled(); PushButton("Distance").disabled(); PushButton("Align").disabled() }
      HStack(spacing: 5) { PushButton("Equal spacing").disabled(); PushButton("Symmetric").disabled(); PushButton("Angle").disabled() }
      HStack(spacing: 5) { PushButton("Lock position"); PushButton("Show all", checked: true) }
      Text("Centre on: select the part, then the part, face or opening to put it in the middle of").foregroundStyle(.secondary)
      Text("Concentric: select something round on the part, then something round on another one").foregroundStyle(.secondary)
      Text("Distance: select the part or an edge of it, then the part, face or edge to measure from").foregroundStyle(.secondary)
      Text("… one line for each of the others").foregroundStyle(.secondary)
    }
    OtherState(when: "The opening is gone", width: 420) {
      VStack(alignment: .leading, spacing: 4) {
        Text("Display is centred on Screen window").foregroundStyle(.red)
        Text("Screen window is no longer there, so this holds the place where it was. Pick it again.").foregroundStyle(.red)
        HStack(spacing: 4) { PushButton("Pick again"); PushButton("Turn off"); PushButton("Delete") }
      }
      .padding(6).background(.surface).border(.red).cornerRadius(3)
    }
  }
}
.padding(4)
```

**States.**

- state nothing selected: → "Select a part to position"
- state lost reference: what a constraint holds to no longer exists → the constraint turns red with "Pick again"; the part stays where it was

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Constraint buttons | selection | "Centre on", "Concentric", "Distance", "Align", "Equal spacing", "Symmetric", "Angle" and "Lock position"; those that do not fit the selection are hidden, and "Show all" reveals them with what to select; while a constraint is made or changed, only its own button is shown |
| Value | constraint | Number field that accepts parameters, for "Distance", "Equal spacing" and "Angle"; "Straight", "Across" and "Up and down" choose how a distance is measured, "Level" and "One above the other" how parts are aligned |
| Constraint list | part | In words: "Display is centred on Screen window", each with "Edit", "Turn off" and "Delete"; one that is off says so and has "Turn on" |
| State | solver | "✓ Placed", "Partly placed: can slide left and right" or "Free" |
| Conflict card | solver | The same card as in sketches, in the view beside the part, naming the constraints involved and saying what each choice removes: "Keep 12 · removes: …", "Remove another rule instead", "Keep 10 mm", "Show (10 mm), don't enforce it" |
| Marks in the view | all parts of the open assembly | While the panel is open, or when the assembly has a positioning constraint: a free part is drawn faint and dashed with the tag "free", a partly placed one has a blue arrow for each way it can still go, and a placed one is drawn plainly; the tree says "Pi Zero · free" |

</div>

**Entry and exit.**

- entry: "Position" in the toolbar, or a part's right-click menu
- The part that is picked first is the one that moves; the first click on it picks the whole part, another click on the same face picks that face, and an edge or a hole picks itself
- Enter adds the constraint and Escape goes back one step; a drag moves the part only in the ways that are still free

## UX requirements

### UXR-ASM-001 Placed, partly placed and free look different without colour { #uxr-asm-001 }

A free part is drawn faint, with its own edges dashed in the ink that solid parts have; the arrows are blue. The edges and the shape of the marks carry the difference, so it does not rest on colour.

An assembly without any positioning constraint shows no marks, since every part of it that no joint holds would be dashed. The count in the status block is always there.

| | Statement |
|---|---|
| C1 | Placed parts MUST be drawn solid; partly placed parts MUST show an arrow for each direction still free; free parts MUST have a dashed outline and a "free" tag, in the shaded displays; without shading the tag alone marks them. |
| C2 | The three states MUST be distinguishable in a black-and-white screenshot. |
| C3 | The marks MUST be shown while the Position panel is open or the open assembly has a positioning constraint, and MUST be left out while parts are drawn apart by Explode. |
| V1 | Convert a screenshot with all three states to grayscale and name the state of each part. |
