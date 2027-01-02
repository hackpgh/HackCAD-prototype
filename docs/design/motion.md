# Motion tools and studies

## Use cases

### UC-MOTION-01 Make a matched gear pair { #uc-motion-01 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [DLG-MOTION-01](#dlg-motion-01), [SCR-MOTION-02](#scr-motion-02) | [FL-MOTION-01](#fl-motion-01) |

**Serves.** [F-MOT-1](../definition/features/mot.md#f-mot-1-gear-belt-lead-screw-and-rack-links-drive) · **Satisfies.** F-MOT-1.AC1, F-MOT-1.AC2, F-MOT-1.AC4, F-MOT-1.AC5

**Goal.** Get two gears that mesh, turn and can be driven (SRC-15's UC-09).

**Preconditions.**

1. The Motion tool set is on.

**Trigger.** The member clicks Gear, then Pair.

**Main success scenario.**

1. The member picks a face, or two existing shafts, in the Gear pair panel (DLG-MOTION-01).
2. The member sets Ratio 3 : 1 and Tooth size Medium and sees 20 and 60 teeth, 40 mm apart.
3. The member drags the pinion around the large gear and clicks OK.
4. Both gears appear with their revolute joints and the link already in the Joints list.
5. The member right-clicks the pinion and chooses Drive this gear, then NEMA 17.
6. In Assembly the member clicks the link, then Check mesh (SCR-MOTION-02).

**Alternatives and exceptions.**

- **2a** no whole-tooth pair fits between the shafts → the nearest ratios and other tooth sizes are offered as buttons.
- **2b** the pinion has fewer teeth than can be printed → the field says "At least 12 teeth" and OK is unavailable.
- **5a** the motor does not fit under the pinion → the motor is shown in red with the part it hits, and Other side is offered.
- **6a** teeth collide → the angle is shown, with More backlash and Move apart.

**Postconditions and record.** Two gears, two joints, one link and, if chosen, a motor with its slots are stored as one step that can be undone.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-MOTION-02 Lay out a belt drive { #uc-motion-02 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [DLG-MOTION-02](#dlg-motion-02), [SCR-MOTION-02](#scr-motion-02) | [FL-MOTION-02](#fl-motion-02) |

**Serves.** [F-MOT-1](../definition/features/mot.md#f-mot-1-gear-belt-lead-screw-and-rack-links-drive) · **Satisfies.** F-MOT-1.AC3, F-MOT-1.AC6

**Goal.** Connect a motor to a sliding part with a belt, or a screw (SRC-15's UC-14).

**Preconditions.**

1. A rail and a carriage with a slider joint exist.

**Trigger.** The member drags a motor near a rail end.

**Main success scenario.**

1. The motor snaps to the rail end; the member chooses Belt side: Back and drags the offset if needed (SCR-MOTION-02).
2. The member turns on Add pulley: GT2 20T on shaft and clicks Place.
3. The member clicks Belt drive, then the motor's pulley, the idler and the carriage (DLG-MOTION-02).
4. The panel shows 40 mm per motor turn, the loop length, the length to buy and the steps per mm; the member clicks OK.

**Alternatives and exceptions.**

- **3a** a closed belt is chosen and no stock length fits → the nearest stock length is used, with how far to move the idler.
- **3b** the pulleys are not in one plane → the panel gives the offset and offers Line up pulleys.
- **3c** the belt would pass through a part → the part is named and the belt is drawn in red.
- **3d** the axis uses a lead screw or rack → the member picks Lead screw or Rack in Links instead, and its pitch is read from the part.

**Postconditions and record.** The belt, its clamp and the link are stored, and the belt is on the BOM with its cut length.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-MOTION-03 Test and tune a mechanism { #uc-motion-03 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-MOTION-01](#scr-motion-01) | [FL-MOTION-03](#fl-motion-03) |

**Serves.** [F-MOT-2](../definition/features/mot.md#f-mot-2-drag-to-test-and-motion-studies) · **Satisfies.** F-MOT-2.AC1, F-MOT-2.AC2, F-MOT-2.AC3, F-MOT-2.AC4, F-MOT-2.AC5

**Goal.** See the whole movement, find clashes, and tune it.

**Preconditions.**

1. At least one joint can move.

**Trigger.** The member clicks Motion in the Assembly workspace.

**Main success scenario.**

1. The member clicks Test full travel; each joint runs to both limits, then all together (SCR-MOTION-01).
2. The panel lists collisions and tight clearances.
3. The member chooses One turn of motor and Plot ▸ Rocker angle, then drags the scrubber.
4. The member changes rocker_l in Parameters and clicks Run again.

**Alternatives and exceptions.**

- **1a** a joint has no limits → it is run through one turn if it is revolute, and left out with a note if it slides.
- **2a** a collision is found → playback stops at the first contact and both parts are outlined in red.
- **4a** the mechanism can no longer move → the study says at which angle it stops.
- **1b** the case has buttons → Press buttons checks each cap against its switch.

**Postconditions and record.** The study is stored and can be run again; its result shows the values that it was run with.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-MOTION-04 Design a linkage and mirror it { #uc-motion-04 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [DLG-MOTION-03](#dlg-motion-03), [DLG-MOTION-04](#dlg-motion-04), [DLG-MOTION-05](#dlg-motion-05), [DLG-MOTION-01](#dlg-motion-01) | [FL-MOTION-04](#fl-motion-04) |

**Serves.** [F-MOT-3](../definition/features/mot.md#f-mot-3-linkages-and-mechanism-mirroring) · **Satisfies.** F-MOT-3.AC1, F-MOT-3.AC2, F-MOT-3.AC3, F-MOT-3.AC4, F-MOT-3.AC5, F-MOT-3.AC6

**Goal.** Find lengths that give the motion, make the bars, and copy the mechanism to the other side.

**Preconditions.**

1. The Motion tool set is on and a sketch is open.

**Trigger.** The member clicks Linkage in the Motion group.

**Main success scenario.**

1. The member clicks the two fixed pivots and types the lengths (DLG-MOTION-03).
2. The Check row reads "Crank-rocker · crank turns fully · rocker swings 43°".
3. The member finishes the sketch and clicks Make links with thickness, width and pin size (DLG-MOTION-04).
4. After joints and a motor are added, the member selects the mechanism and clicks Mirror mechanism (DLG-MOTION-05).

**Alternatives and exceptions.**

- **2a** the lengths do not close → "These bars cannot meet: the ground is longer than the other three together".
- **2b** the member knows the swing but not the lengths → Suggest takes the angle and proposes a rocker length to accept.
- **4a** the mirrored crank cannot sit on the same shaft → Shared input is turned off, with the reason, and a separate drive is offered.
- **1a** the member needs a cam, bevel pair or worm → Gear ▸ Cam, Bevel pair or Worm opens its own panel.

**Postconditions and record.** The linkage, its bars and the mirrored mechanism are stored and linked to the first side.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-MOTION-05 Check a lift against its spring { #uc-motion-05 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [DLG-MOTION-06](#dlg-motion-06) | [FL-MOTION-05](#fl-motion-05) |

**Serves.** [F-MOT-4](../definition/features/mot.md#f-mot-4-spring-and-lift-hardware-check) · **Satisfies.** F-MOT-4.AC1, F-MOT-4.AC2, F-MOT-4.AC3, F-MOT-4.AC4

**Goal.** Choose lift hardware that suits the panel it carries.

**Preconditions.**

1. The moving panel has a material.

**Trigger.** The member inserts two of Lift-top mechanism, spring assist in Assembly.

**Main success scenario.**

1. The member joins each mechanism to the frame and to the panel; the mounting rules are shown (DLG-MOTION-06).
2. The member reads the weight bar, which is amber: 10.2 lb against 14 to 22 lb.
3. The member clicks Use Lift-top mechanism, light-duty; both are replaced, and the result is green.
4. The member drags the panel up and checks the clearance.

**Alternatives and exceptions.**

- **2a** the panel has no material → "Weight unknown" and "Set a material for Lift panel.", without a colour; the member sets it or types the weight.
- **3a** no model in the library suits → the bar stays as it is, and the dialog says what range to look for.
- **2b** one mechanism is in use and the range is stated for a pair → "Not clear", without a colour, and the panel says that one is missing.
- **3b** the other model has another mounting pattern → the new ones stand in the old place without joints, and the panel says to place and join them again.

**Postconditions and record.** The chosen mechanism is in the assembly and on the BOM.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

## Flows

### FL-MOTION-01 Finding a gear pair that fits { #fl-motion-01 }

Use case [UC-MOTION-01](#uc-motion-01) · screens [DLG-MOTION-01](#dlg-motion-01), [SCR-MOTION-02](#scr-motion-02)

**Flow chart.**

```mermaid
flowchart TD
  N1(["Ratio and tooth size set"])
  N2{"Is the distance between shafts fixed?"}
  N3["Use a pinion of 20 teeth or more that gives whole teeth"]
  N4{"Do whole teeth fit the distance at this ratio?"}
  N5["Offer the two nearest ratios and any tooth size that fits"]
  N6{"Both gears at least 12 teeth?"}
  N7(["Show both gears meshing"]):::done
  N8["Say the minimum and offer a smaller tooth size"]
  N1 --> N2
  N2 -- "yes" --> N4
  N2 -- "no" --> N3
  N3 --> N6
  N4 -- "yes" --> N6
  N4 -- "no" --> N5
  N5 --> N2
  N6 -- "yes" --> N7
  N6 -- "no" --> N8
  N8 --> N2
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** The panel never shows an error without a button that leads to a working pair.

### FL-MOTION-02 Lay out a belt drive { #fl-motion-02 }

Use case [UC-MOTION-02](#uc-motion-02) · screens [DLG-MOTION-02](#dlg-motion-02), [SCR-MOTION-02](#scr-motion-02)

**Flow chart.**

```mermaid
flowchart TD
  N1(["The member drags a motor near a rail end"])
  N2["The motor snaps to the rail end; the member chooses Belt side: Back and drags…"]
  N3["The member turns on Add pulley: GT2 20T on shaft and clicks Place"]
  N4["The member clicks Belt drive, then the motor's pulley, the idler and the…"]
  N5{"a closed belt is chosen and no stock length fits?"}
  N6{"the pulleys are not in one plane?"}
  N7{"the belt would pass through a part?"}
  N8{"the axis uses a lead screw or rack?"}
  N9["The panel shows 40 mm per motor turn, the loop length, the length to buy and…"]
  N10(["The belt, its clamp and the link are stored, and the belt is on the BOM with…"]):::done
  N11(["the nearest stock length is used, with how far to move the idler"]):::done
  N12(["the panel gives the offset and offers Line up pulleys"]):::done
  N13(["the part is named and the belt is drawn in red"]):::done
  N14(["the member picks Lead screw or Rack in Links instead, and its pitch is read…"]):::done
  N1 --> N2
  N2 --> N3
  N3 --> N4
  N4 --> N5
  N5 -- "yes" --> N11
  N5 -- "no" --> N6
  N6 -- "yes" --> N12
  N6 -- "no" --> N7
  N7 -- "yes" --> N13
  N7 -- "no" --> N8
  N8 -- "yes" --> N14
  N8 -- "no" --> N9
  N9 --> N10
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** _Timing, concurrency, what happens when the app is closed mid-task._

### FL-MOTION-03 Test and tune a mechanism { #fl-motion-03 }

Use case [UC-MOTION-03](#uc-motion-03) · screens [SCR-MOTION-01](#scr-motion-01)

**Flow chart.**

```mermaid
flowchart TD
  N1(["The member clicks Motion in the Assembly workspace"])
  N2["The member clicks Test full travel; each joint runs to both limits, then all…"]
  N3{"a joint has no limits?"}
  N4{"the case has buttons?"}
  N5["The panel lists collisions and tight clearances"]
  N6{"a collision is found?"}
  N7["The member chooses One turn of motor and Plot ▸ Rocker angle, then drags the…"]
  N8["The member changes rocker_l in Parameters and clicks Run again"]
  N9{"the mechanism can no longer move?"}
  N10(["The study is stored and can be run again; its result shows the values that it…"]):::done
  N11(["it is run through one turn if it is revolute, and left out with a note if it…"]):::done
  N12(["Press buttons checks each cap against its switch"]):::done
  N13(["playback stops at the first contact and both parts are outlined in red"]):::done
  N14(["the study says at which angle it stops"]):::done
  N1 --> N2
  N2 --> N3
  N3 -- "yes" --> N11
  N3 -- "no" --> N4
  N4 -- "yes" --> N12
  N4 -- "no" --> N5
  N5 --> N6
  N6 -- "yes" --> N13
  N6 -- "no" --> N7
  N7 --> N8
  N8 --> N9
  N9 -- "yes" --> N14
  N9 -- "no" --> N10
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** _Timing, concurrency, what happens when the app is closed mid-task._

### FL-MOTION-04 Design a linkage and mirror it { #fl-motion-04 }

Use case [UC-MOTION-04](#uc-motion-04) · screens [DLG-MOTION-03](#dlg-motion-03), [DLG-MOTION-04](#dlg-motion-04), [DLG-MOTION-05](#dlg-motion-05), [DLG-MOTION-01](#dlg-motion-01)

**Flow chart.**

```mermaid
flowchart TD
  N1(["The member clicks Linkage in the Motion group"])
  N2["The member clicks the two fixed pivots and types the lengths (DLG-MOTION-03)"]
  N3{"the member needs a cam, bevel pair or worm?"}
  N4["The Check row reads 'Crank-rocker · crank turns fully · rocker swings 43°'"]
  N5{"the lengths do not close?"}
  N6{"the member knows the swing but not the lengths?"}
  N7["The member finishes the sketch and clicks Make links with thickness, width…"]
  N8["After joints and a motor are added, the member selects the mechanism and…"]
  N9{"the mirrored crank cannot sit on the same shaft?"}
  N10(["The linkage, its bars and the mirrored mechanism are stored and linked to the…"]):::done
  N11(["Gear ▸ Cam, Bevel pair or Worm opens its own panel"]):::done
  N12(["'These bars cannot meet: the ground is longer than the other three together'"]):::done
  N13(["Suggest takes the angle and proposes a rocker length to accept"]):::done
  N14(["Shared input is turned off, with the reason, and a separate drive is offered"]):::done
  N1 --> N2
  N2 --> N3
  N3 -- "yes" --> N11
  N3 -- "no" --> N4
  N4 --> N5
  N5 -- "yes" --> N12
  N5 -- "no" --> N6
  N6 -- "yes" --> N13
  N6 -- "no" --> N7
  N7 --> N8
  N8 --> N9
  N9 -- "yes" --> N14
  N9 -- "no" --> N10
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** _Timing, concurrency, what happens when the app is closed mid-task._

### FL-MOTION-05 Check a lift against its spring { #fl-motion-05 }

Use case [UC-MOTION-05](#uc-motion-05) · screens [DLG-MOTION-06](#dlg-motion-06)

**Flow chart.**

```mermaid
flowchart TD
  N1(["The member inserts two of Lift-top mechanism, spring assist in Assembly"])
  N2["The member joins each mechanism to the frame and to the panel; the mounting rules are shown"]
  N3["The member reads the weight bar, which is amber: 10.2 lb against 14 to 22 lb"]
  N4{"the panel has no material?"}
  N5["The member clicks Use Lift-top mechanism, light-duty; both are replaced, and the result is green"]
  N6{"no model in the library suits?"}
  N7["The member drags the panel up and checks the clearance"]
  N8(["The chosen mechanism is in the assembly and on the BOM"]):::done
  N9(["No colour: 'Weight unknown', 'Set a material for Lift panel.'"]):::done
  N10(["the bar stays as it is, and the dialog says what range to look for"]):::done
  N11{"the range is stated for a pair and one is in use?"}
  N12(["No colour: 'Not clear', and the panel says that one is missing"]):::done
  N13{"the other model has another mounting pattern?"}
  N14["The member places and joins the new mechanisms again, as the panel says"]
  N1 --> N2
  N2 --> N3
  N3 --> N4
  N4 -- "yes" --> N9
  N4 -- "no" --> N11
  N5 --> N13
  N6 -- "yes" --> N10
  N6 -- "no" --> N5
  N7 --> N8
  N11 -- "yes" --> N12
  N11 -- "no" --> N6
  N13 -- "yes" --> N14
  N13 -- "no" --> N7
  N14 --> N7
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** _Timing, concurrency, what happens when the app is closed mid-task._

## Screens

### DLG-MOTION-01 Gear pair { #dlg-motion-01 }

**Kind:** Panel · **Use cases:** [UC-MOTION-01](#uc-motion-01), [UC-MOTION-04](#uc-motion-04) · **Status:** draft

**Purpose.** Starts from what members know, the ratio, and keeps engineering terms one click away.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/motion"
@Screen(title: "camera slider — HackCAD", id: "DLG-MOTION-01", device: .fit, chrome: "none")

VStack(alignment: .leading, spacing: 14) {
  Titled(title: "camera slider") {
    AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], tab: "Assembly", type: "3D print", units: "mm · 0.01", selected: "Gear pair", hint: "Drag the small gear round the large one to move it · OK keeps the pair · Esc closes the panel") tools: {
      AssemblyTools(on: "Make gears")
    } left: {
      Label("Assembly tree")
      TreeWidget {
        TreeWidgetItem("Rail") { ProcessChip(process: "cut") }
        TreeWidgetItem("Motor end plate") { ProcessChip(process: "print") }
        TreeWidgetItem("Idler end plate") { ProcessChip(process: "print") }
        TreeWidgetItem("Carriage") { ProcessChip(process: "print", on: true) }.selected()
        TreeWidgetItem("V-wheel kit × 4") { ProcessChip(process: "bought") }
        TreeWidgetItem("GT2 belt, open") { ProcessChip(process: "bought") }
      }
      .frame(maxHeight: .infinity)
      Label("Library")
      ListWidget { ListWidgetItem("Motion").selected(); ListWidgetItem("Hardware"); ListWidgetItem("Electronics") }
    } viewport: {
      ZStack { Viewport(picture: "DLG-MOTION-01/viewport.svg", cube: "shared/cube-iso.svg") }.id("E8")
    } right: {
      VBoxLayout(alignment: .leading, spacing: 12) {
        HStack(spacing: 8) { Text("Gear pair").bold(); Callout(9) }
        HStack(spacing: 4) { PushButton("Spur", checked: true); PushButton("Bevel"); PushButton("Worm"); PushButton("Cam") }.id("E9")
        HStack(spacing: 6) { Label("Ratio").frame(width: 66); LineEdit("3 : 1").state(.focused).frame(width: 130).id("E1"); Callout(1) }
        VStack(alignment: .leading, spacing: 6) {
          HStack(spacing: 8) { Label("Tooth size"); Callout(2) }
          VStack(alignment: .leading, spacing: 6) {
            HStack(spacing: 4) { PushButton("Fine"); PushButton("Medium", checked: true); PushButton("Coarse"); Text("module 1").foregroundStyle(.secondary) }
            Text("At least 12 teeth on this printer").foregroundStyle(.secondary)
          }
          .id("E2")
        }
        HStack(spacing: 6) { Label("Teeth").frame(width: 66); HStack(spacing: 6) { LineEdit("20").frame(width: 52); Text("and"); LineEdit("60").frame(width: 52) }.id("E3"); Callout(3) }
        HStack(spacing: 6) { Label("Place on").frame(width: 66); VStack(alignment: .leading, spacing: 4) { HStack(spacing: 4) { PushButton("Flat face", checked: true); PushButton("Two shafts") }; PushButton("Carriage · flat face") }.id("E4"); Callout(4) }
        HStack(spacing: 6) { Label("Distance").frame(width: 66); Text("40 mm between centres").bold().id("E5"); Callout(5) }
        HStack(spacing: 8) { Text("▾ More").bold(); Callout(6) }
        VStack(alignment: .leading, spacing: 6) {
          HStack(spacing: 6) { Label("Module").frame(width: 96); LineEdit("1").frame(width: 60) }
          HStack(spacing: 6) { Label("Pressure angle").frame(width: 96); LineEdit("20°").frame(width: 60) }
          HStack(spacing: 6) { Label("Backlash").frame(width: 96); LineEdit("0.22 mm").frame(width: 60) }
          Text("from your printer").foregroundStyle(.secondary)
          HStack(spacing: 6) { Label("Width").frame(width: 96); LineEdit("8 mm").frame(width: 60) }
        }
        .id("E6")
        Spacer()
        PanelEnd()
      }
      .padding(6).frame(maxHeight: .infinity)
    } history: {
      Step(label: "Mirror"); Step(label: "Carriage"); Step(label: "Wheels"); Step(label: "Gear pair · preview", state: "active"); RollbackBar()
    }
  }
  OtherState(when: "Two shafts picked, and no whole teeth fit between them at this ratio", width: 560) {
    HStack(spacing: 8) { Label("Ratio").frame(width: 66); LineEdit("2.5 : 1").frame(width: 90); Spacer().frame(width: 20); Label("Place on"); LineEdit("Motor shaft, Pan shaft").frame(width: 170) }
    HStack(spacing: 8) { Label("Distance").frame(width: 66); Image(systemName: "lock.fill"); Text("40 mm between centres").bold(); Text("fixed by the shafts").foregroundStyle(.secondary) }
    HStack(spacing: 8) { VStack(alignment: .leading, spacing: 4) { PushButton("2.48 : 1 (23 and 57 teeth) · Medium teeth"); PushButton("2.64 : 1 (22 and 58 teeth) · Medium teeth") }.id("E7"); Callout(7) }
    PanelEnd(ready: false)
  }
}
.padding(4)
```

**States.**

- state fits: → E8 with a check mark
- state does not fit: → E7, and OK unavailable

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Ratio | member | First field, such as 3 : 1; when whole teeth cannot give it, a line below says "Whole teeth give 3.143 : 1 instead of 3.141 : 1, with 21 and 66 teeth." and the field keeps what was asked for |
| Tooth size | member | "Fine", "Medium" or "Coarse", with the module beside it and "At least 12 teeth on this printer" |
| Teeth | result | 20 "and" 60, editable |
| Place on | pick | "Flat face", which a click in the view picks, or "Two shafts", shafts or round holes, the small gear first; with two shafts the distance is "fixed by the shafts" and shown with a lock |
| Distance | result | "40 mm between centres" |
| More | member | Closed at first: "Module", "Pressure angle", "Backlash" and "Width", each explained in one line on hover; backlash reads "from your printer" until another is typed, and then has "Use the printer's" |
| Offers | fit result | A button for each pair that fits instead, with its ratio, teeth and tooth size, such as "2.48 : 1 (23 and 57 teeth) · Medium teeth"; a click takes it |
| Mesh preview | geometry | Both gears drawn meshing, with the contact enlarged, in the panel; the view shows both outlines where they will stand |
| Kind | - | Spur by default; Bevel, Worm and Cam open with their own fields. Not built yet (#113) |

</div>

**Entry and exit.**

- entry: Gear in the Motion tools of Model, or "Make gears" in Assembly; it opens in Assembly, and OK goes on to the new link, where the teeth are checked and a motor is added. "Change the gears" at the link opens it again for the same gears
- Dragging the pinion in the viewport while the panel is open moves it around the large gear at a fixed distance; Esc during the drag puts it back

### DLG-MOTION-02 Belt drive { #dlg-motion-02 }

**Kind:** Panel · **Use cases:** [UC-MOTION-02](#uc-motion-02) · **Status:** draft

**Purpose.**

Three clicks give a belt that fits, its length and the numbers for the firmware.

A slot is asked for and not read from the model, because a hole in a plate does not say what may move in it.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/motion"
@Screen(title: "camera slider — HackCAD", id: "DLG-MOTION-02", device: .fit, chrome: "none")

VStack(alignment: .leading, spacing: 14) {
  Titled(title: "camera slider") {
    AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], tab: "Assembly", type: "3D print", units: "mm · 0.01", selected: "Belt 1370 mm", hint: "Click the pulley, then the idler, then where the belt clamps") tools: {
      AssemblyTools(on: "Links ▾")
    } left: {
      Label("Assembly tree")
      TreeWidget {
        TreeWidgetItem("Rail") { ProcessChip(process: "cut") }
        TreeWidgetItem("End plate × 2") { ProcessChip(process: "print") }
        TreeWidgetItem("Carriage") { ProcessChip(process: "print") }
        TreeWidgetItem("NEMA 17") { ProcessChip(process: "bought") }
        TreeWidgetItem("GT2 pulley 20T") { ProcessChip(process: "bought") }
        TreeWidgetItem("GT2 idler") { ProcessChip(process: "bought") }
      }
      .frame(maxHeight: .infinity)
      Label("Joints")
      VStack(alignment: .leading, spacing: 2) {
        JointRow(mark: "slider", name: "Carriage on Rail", detail: "Slider · 0 to 500 mm")
        JointRow(mark: "fixed", name: "NEMA 17 to End plate", detail: "Fixed")
      }
      .padding(4).frame(maxWidth: .infinity).background(.surface).border(.separator)
    } viewport: {
      Viewport(picture: "DLG-MOTION-02/viewport.svg")
    } right: {
      VBoxLayout(alignment: .leading, spacing: 12) {
        HStack(spacing: 8) { Text("Belt drive").bold(); Callout(1) }
        FormLayout {
          FormRow("Pulley:") { LineEdit("GT2 pulley 20T") }
          FormRow("Idler:") { LineEdit("GT2 idler") }
          FormRow("Clamp on:") { LineEdit("Carriage") }
        }
        .id("E1")
        HStack(spacing: 6) { Label("Belt"); ComboBox(items: ["Open belt with clamp", "Closed loop"], currentText: "Open belt with clamp").frame(width: 170).id("E2"); Callout(2) }
        Separator()
        HStack(spacing: 6) { Label("Ratio").frame(width: 50); Text("40 mm per motor turn").bold().id("E3"); Callout(3) }
        HStack(spacing: 6) {
          Label("Length").frame(width: 50)
          VStack(alignment: .leading, spacing: 4) { Text("Loop 1370 mm"); Text("Buy 1450 mm").bold() }.id("E4")
          Callout(4)
        }
        Separator()
        HStack(spacing: 8) { Text("For the firmware").bold(); Callout(5) }
        VStack(alignment: .leading, spacing: 6) {
          Text("80.00 steps per mm").bold()
          HStack(spacing: 6) { Label("Microstepping"); ComboBox(items: ["1/8", "1/16", "1/32"], currentText: "1/16").frame(width: 80) }
        }
        .id("E5")
        Spacer()
        PanelEnd()
      }
      .padding(6).frame(maxHeight: .infinity)
    } history: {
      Step(label: "Carriage"); Step(label: "Wheels"); Step(label: "Slider: Carriage"); Step(label: "Belt drive · preview", state: "active"); RollbackBar()
    }
  }
  OtherState(when: "With a closed loop", width: 460) {
    HStack(spacing: 8) { Label("Belt").frame(width: 50); ComboBox(items: ["Open belt with clamp", "Closed loop"], currentText: "Closed loop").frame(width: 170) }
    HStack(spacing: 8) { Label("Closed loop of").frame(width: 100); LineEdit("240 mm").frame(width: 84).id("E7"); Callout(7) }
    HStack(spacing: 8) { Label("Idler slot ±").frame(width: 100); LineEdit("5 mm").frame(width: 84).id("E8"); Callout(8) }
    HStack(spacing: 8) { HStack(spacing: 8) { Text("Move the idler 2.0 mm away from the motor"); PushButton("Move it") }.id("E6"); Callout(6) }
  }
}
.padding(4)
```

**States.**

- state picking: → the next pick is named, such as "Now click the idler"
- state not lined up: → "The pulleys are 3 mm out of line" with "Line up pulleys", which moves the idler along its shaft
- state blocked: → "The belt runs into Post, drawn in red."; the belt can still be made

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Pulley, Idler, Clamp on | picks | Three picks in order, each named when it is made; a click on a name picks that one again |
| Belt | member | "Open belt with clamp", or "Closed loop", which needs no clamp when the idler turns a shaft |
| Ratio | result | "40 mm per motor turn" |
| Length | result | "Loop 1370 mm" and "Buy 1450 mm", or "Buy the closed loop of 232 mm" |
| For the firmware | motor and microstepping | "80.00 steps per mm" with a "Microstepping" list, 1/16 by default |
| Idler move | closed loop | "Move the idler 2.0 mm away from the motor" with "Move it" |
| Closed loop of | closed loop | The nearest closed loop of the library, or the length of one that the member has |
| Idler slot ± | closed loop | How far the idler can be moved to each side; a loop that needs more is refused. 0 stands for no slot given, and then nothing is refused |

</div>

**Entry and exit.**

- entry: "Belt drive" in the Links menu, or "Change the belt" at its link, where the pulleys and the clamp are fixed

### DLG-MOTION-03 Linkage { #dlg-motion-03 }

**Kind:** Panel · **Use cases:** [UC-MOTION-04](#uc-motion-04) · **Status:** draft

**Purpose.** Names what the lengths will do before anything is built.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/motion"
@Screen(title: "flying toaster — HackCAD", id: "DLG-MOTION-03", device: .wide)

AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], tab: "Model", type: "3D print", units: "mm · 0.01", selected: "Linkage", hint: "Type the lengths, or turn the crank to see the motion") tools: {
  ToolButton("Line"); ToolButton("Rectangle"); ToolButton("Circle"); ToolButton("Slot"); ToolButton("Arc"); ToolButton("Spline"); ToolButton("Dimension"); ToolButton("Constrain"); Separator(); ToolButton("Linkage", checked: true); Separator(); PushButton("Finish sketch")
} left: {
  Label("Model tree")
  TreeWidget {
    TreeWidgetItem("Body left") { ProcessChip(process: "print") }
    TreeWidgetItem("Body right") { ProcessChip(process: "print") }
    TreeWidgetItem("N20 motor") { ProcessChip(process: "bought") }
    TreeWidgetItem("Sketch: linkage").selected()
  }
  .frame(maxHeight: .infinity)
} viewport: {
  ZStack { Viewport(picture: "DLG-MOTION-03/viewport.svg") }.id("E4")
} right: {
  VBoxLayout(alignment: .leading, spacing: 12) {
    HStack(spacing: 8) { Text("Linkage").bold(); Spacer(); Text("Lengths"); Callout(1) }
    FormLayout {
      FormRow("Crank:") { LineEdit("crank_r"); Text("6 mm").frame(width: 48) }
      FormRow("Coupler:") { LineEdit("coupler_l"); Text("30 mm").frame(width: 48) }
      FormRow("Rocker:") { LineEdit("rocker_l").state(.focused); Text("18 mm").frame(width: 48) }
      FormRow("Ground:") { LineEdit("ground_l").disabled(); Text("28 mm").frame(width: 48) }
    }
    .id("E1")
    Text("Ground comes from the two pivots").foregroundStyle(.secondary)
    HStack(spacing: 8) { Text("Check").bold(); Callout(2) }
    Text("✓ Crank-rocker · crank turns fully · rocker swings 43°").foregroundStyle(.green)
      .padding(8).frame(maxWidth: .infinity, alignment: .leading).background(.surface).border(.green).cornerRadius(3).id("E2")
    Separator()
    HStack(spacing: 8) { Text("Suggest").bold(); Callout(3) }
    VStack(alignment: .leading, spacing: 8) {
      HStack(spacing: 6) { Label("Swing"); LineEdit("51°").frame(width: 70); PushButton("Suggest") }
      HStack(spacing: 8) { Text("Rocker 15 mm").bold(); Spacer(); PushButton("Use this") }
    }
    .id("E3")
    Spacer()
    PanelEnd()
  }
  .padding(6).frame(maxHeight: .infinity)
} history: {
  Step(label: "Body"); Step(label: "Shell"); Step(label: "Split"); Step(label: "N20 motor"); Step(label: "Sketch: linkage", state: "active"); RollbackBar()
}
```

**States.**

- state works: → check mark and the type
- state partial: the crank cannot turn fully → amber, "The crank turns only 140°"
- state impossible: → red, with the reason

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Lengths | member | Crank, Coupler, Rocker and Ground, which accept parameters; ground comes from the two pivots |
| Check row | calculation | Type, whether the crank turns fully, and the swing, updated at each key press |
| Suggest | target swing | Angle field, then a proposed rocker length with a ghost and Use this |
| Turn the crank | - | Handle that moves the sketch through its motion |

</div>

**Entry and exit.**

- entry: Linkage in the Motion group while sketching

### DLG-MOTION-04 Make links { #dlg-motion-04 }

**Kind:** Panel · **Use cases:** [UC-MOTION-04](#uc-motion-04) · **Status:** draft

**Purpose.** Turns the sketch into parts that pass over each other.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/motion"
@Screen(title: "flying toaster — HackCAD", id: "DLG-MOTION-04", device: .wide)

AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], tab: "Model", type: "3D print", units: "mm · 0.01", selected: "Sketch: linkage", hint: "Check the sizes, then press Enter to make the three links") tools: {
  MotionTools(on: "Make links")
} left: {
  Label("Model tree")
  TreeWidget {
    TreeWidgetItem("Body left") { ProcessChip(process: "print") }
    TreeWidgetItem("Body right") { ProcessChip(process: "print") }
    TreeWidgetItem("N20 motor") { ProcessChip(process: "bought") }
    TreeWidgetItem("Sketch: linkage").selected()
  }
  .frame(maxHeight: .infinity)
  Label("Library")
  ListWidget { ListWidgetItem("Motion").selected(); ListWidgetItem("Hardware"); ListWidgetItem("Electronics") }
} viewport: {
  Viewport(picture: "DLG-MOTION-04/viewport.svg", cube: "shared/cube-iso.svg")
} right: {
  VBoxLayout(alignment: .leading, spacing: 12) {
    HStack(spacing: 8) { Text("Make links").bold(); Callout(1) }
    FormLayout {
      FormRow("Thickness:") { LineEdit("3 mm").state(.focused) }
      FormRow("Width:") { LineEdit("6 mm") }
      FormRow("Pin diameter:") { LineEdit("2 mm") }
    }
    .id("E1")
    HStack(spacing: 6) { Label("Pin fit"); ComboBox(items: ["Running fit", "Press fit"], currentText: "Running fit").frame(width: 150).id("E2"); Callout(2) }
    Separator()
    VStack(alignment: .leading, spacing: 8) {
      HStack(spacing: 6) { CheckBox("Stack in layers", checked: true); Callout(3) }
      Image("DLG-MOTION-04/layers.svg").resizable().frame(width: 250, height: 104)
      Text("Layer 1 Crank, layer 2 Coupler, layer 3 Rocker").font(.caption).foregroundStyle(.secondary)
    }
    .id("E3")
    Separator()
    HStack(spacing: 8) { Text("Names").bold(); Callout(4) }
    VStack(spacing: 6) { LineEdit("Crank").frame(width: 256); LineEdit("Coupler").frame(width: 256); LineEdit("Rocker").frame(width: 256) }.frame(width: 256).id("E4")
    Spacer()
    PanelEnd()
  }
  .padding(6).frame(maxHeight: .infinity)
} history: {
  Step(label: "Split"); Step(label: "N20 motor"); Step(label: "Sketch: linkage"); Step(label: "Make links · preview", state: "active"); RollbackBar()
}
```

**States.**

- state too narrow: the pin hole leaves too little wall → "Width must be at least 4.7 mm for a 2 mm pin"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Thickness, Width, Pin diameter | member | 3, 6 and 2 mm |
| Pin fit | printer profile | Running fit by default |
| Stack in layers | - | On by default, with a side picture of the layers |
| Names | linkage | Crank, Coupler and Rocker, editable |

</div>

**Entry and exit.**

- entry: Make links on a selected linkage sketch

### DLG-MOTION-05 Mirror mechanism { #dlg-motion-05 }

**Kind:** Panel · **Use cases:** [UC-MOTION-04](#uc-motion-04) · **Status:** draft

**Purpose.** Copies a whole mechanism in one step, joints and drive included.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/motion"
@Screen(title: "flying toaster — HackCAD", id: "DLG-MOTION-05", device: .wide)

AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], tab: "Model", type: "3D print", units: "mm · 0.01", selected: "Wing mechanism", hint: "Pick a plane or a face to mirror about, then press Enter") tools: {
  MotionTools(on: "Mirror mechanism")
} left: {
  Label("Model tree")
  TreeWidget {
    TreeWidgetItem("Body left") { ProcessChip(process: "print") }
    TreeWidgetItem("Body right") { ProcessChip(process: "print") }
    TreeWidgetItem("N20 motor") { ProcessChip(process: "bought") }
    TreeWidgetItem("Wing mechanism", expanded: true) {
      TreeWidgetItem("Crank") { ProcessChip(process: "print") }
      TreeWidgetItem("Coupler") { ProcessChip(process: "print") }
      TreeWidgetItem("Rocker") { ProcessChip(process: "print") }
    }
    .selected()
  }
  .frame(maxHeight: .infinity)
  Label("Library")
  ListWidget { ListWidgetItem("Motion").selected(); ListWidgetItem("Hardware"); ListWidgetItem("Electronics") }
} viewport: {
  Viewport(picture: "DLG-MOTION-05/viewport.svg", cube: "shared/cube-iso.svg")
} right: {
  VBoxLayout(alignment: .leading, spacing: 14) {
    Text("Mirror mechanism").bold()
    VStack(alignment: .leading, spacing: 6) {
      HStack(spacing: 8) { Label("What is copied"); Callout(1) }
      VStack(alignment: .leading, spacing: 4) { Text("Wing mechanism"); Text("3 bodies, 4 joints, 1 motor").bold() }
        .padding(8).frame(width: 256, alignment: .leading).background(.surface).border(.separator).cornerRadius(3).id("E1")
    }
    VStack(alignment: .leading, spacing: 6) {
      HStack(spacing: 8) { Label("Mirror about"); Callout(2) }
      ComboBox(items: ["Right plane", "Front plane", "Top plane", "Pick a face"], currentText: "Right plane").frame(width: 256).id("E2")
    }
    VStack(alignment: .leading, spacing: 6) {
      HStack(spacing: 8) { CheckBox("Shared input", checked: true).id("E3"); Callout(3) }
      Text("Both sides turn with the same motor").foregroundStyle(.secondary)
    }
    Spacer()
    PanelEnd()
  }
  .padding(6).frame(maxHeight: .infinity)
} history: {
  Step(label: "Make links"); Step(label: "Joints"); Step(label: "Drive: N20 motor"); Step(label: "Wing"); Step(label: "Mirror mechanism · preview", state: "active"); RollbackBar()
}
```

**States.**

- state shaft missing: the mirrored crank has no shaft → "The motor has a shaft on one side only" and E3 turned off

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| What is copied | selection | Bodies, joints and drive with their counts, such as "3 bodies, 4 joints, 1 motor" |
| Mirror about | plane pick | Standard planes or a face |
| Shared input | - | On by default: "Both sides turn with the same motor" |

</div>

**Entry and exit.**

- entry: Mirror mechanism on a selected mechanism

### DLG-MOTION-06 Lift mechanism { #dlg-motion-06 }

**Kind:** Panel · **Use cases:** [UC-MOTION-05](#uc-motion-05) · **Status:** draft

**Purpose.**

Compares the part on the screen with the hardware to be bought.

The panel stays open beside the model and follows every change of it. It shows a colour only when nothing of the weight is unknown, left out or older than the model on the screen, because a wrong green can let a heavy top fall on a hand. A mechanism of the library is one piece, while makers state the range for a pair, so the panel always says both numbers. The two lift-top mechanisms of the library are examples with made-up figures.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/motion"
@Screen(title: "coffee table — HackCAD", id: "DLG-MOTION-06", device: .wide)

AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], tab: "Assembly", type: "Woodworking", selected: "Lift-top mechanism, spring assist × 2", hint: "Weigh what the mechanism lifts before you trust it") tools: {
  AssemblyTools(on: "")
} left: {
  Label("Assembly tree")
  TreeWidget {
    TreeWidgetItem("Leg × 4") { ProcessChip(process: "cut") }
    TreeWidgetItem("Apron × 4") { ProcessChip(process: "cut") }
    TreeWidgetItem("Lift panel") { ProcessChip(process: "cut") }
    TreeWidgetItem("Fixed panel") { ProcessChip(process: "cut") }
    TreeWidgetItem("Lift-top mechanism × 2") { ProcessChip(process: "bought", on: true) }.selected()
  }
  .frame(maxHeight: .infinity)
  Label("Joints of the assembly")
  VStack(alignment: .leading, spacing: 2) {
    JointRow(mark: "fixed", name: "Lift-top mechanism to Apron", detail: "Fixed")
    JointRow(mark: "fixed", name: "Lift panel to Lift-top mechanism", detail: "Fixed")
  }
  .padding(4).frame(maxWidth: .infinity).background(.surface).border(.separator)
} viewport: {
  Viewport(picture: "DLG-MOTION-06/viewport.svg", cube: "shared/cube-iso.svg")
} right: {
  VBoxLayout(alignment: .leading, spacing: 12) {
    Text("Lift mechanism").bold()
    Text("Lift-top mechanism, spring assist · 2 in use,\nrange for 2").foregroundStyle(.secondary)
    VStack(alignment: .leading, spacing: 5) {
      HStack(spacing: 8) { Text("Weight of Lift panel").bold(); Callout(1); Spacer() }
      Image("DLG-MOTION-06/weight.svg").resizable().frame(width: 250, height: 36)
      Text("10.2 lb · range 14 to 22 lb").bold()
    }
    .id("E1")
    VStack(alignment: .leading, spacing: 5) {
      HStack(spacing: 6) { Image(systemName: "exclamationmark.circle").foregroundStyle(.orange); Text("Too light").bold(); Callout(2); Spacer() }
      Text("Lift panel is lighter than the spring range, so it would rise a little on its own.")
      Text("Calculated. What will stand on it isn't counted. The range is made up, as an example: use the one of your maker.")
    }
    .padding(8).frame(maxWidth: .infinity, alignment: .leading).border(.orange, width: 2).cornerRadius(4).id("E2")
    HStack(spacing: 8) { Text("Suggestion").bold(); Callout(3) }
    PushButton("Use Lift-top mechanism, light-duty\n(its range includes 10.2 lb)").frame(width: 256, height: 42).id("E3")
    HStack(spacing: 8) { Text("Mounting rules").bold(); Callout(4) }
    VStack(alignment: .leading, spacing: 3) { Text("Set back 1 1/2 in from the front edge"); Text("Base plates on the inside of the side aprons") }.id("E4")
    HStack(spacing: 8) { Text("What was counted").bold(); Callout(5) }
    Text("Lift panel: 10.2 lb, typed density").id("E5")
    HStack(spacing: 8) { Text("Type a weight").bold(); Callout(6) }
    VStack(alignment: .leading, spacing: 4) { ComboBox(items: ["Lift panel"], currentText: "Lift panel"); HStack(spacing: 6) { LineEdit("0.00 lb"); PushButton("Set") } }.id("E6")
    HStack(spacing: 8) { Text("Good to know").bold(); Callout(7) }
    Text("This mechanism is an example with made-up figures, not a product. …").id("E7")
    Spacer()
    HStack { Spacer(); PushButton("Close") }
    PanelEnd()
  }
  .padding(6).frame(maxHeight: .infinity)
} history: {
  Step(label: "Legs"); Step(label: "Aprons"); Step(label: "Top"); Step(label: "Split"); Step(label: "Lift-top mechanism × 2"); RollbackBar()
}
```

**States.**

- state good: every weight that it may have is in range → green frame, check mark and "Good match"
- state poor: lighter than the range, but at least half of its lower end → amber frame, exclamation circle and "Too light"
- state bad: heavier than the range, or lighter than half of its lower end → red frame, warning triangle and "Too heavy" or "Much too light"
- state unknown: a lifted part has no material or no density → no colour, "Weight unknown" and "Set a material for Lift panel."
- state not clear: the range is stated for another number of mechanisms than are in use, a part rests on something else too, or the weight is not exact enough → no colour, "Not clear" and the reason
- state working out: the parts are being rebuilt or looked at → no colour and no weight, "Working out the weight…"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Weight bar | moving part and spring range | "Weight of Lift panel", a bar with the range in green, amber from half of its lower end, red below and above, the weight as a black marker, and the numbers "10.2 lb · range 14 to 22 lb". Above it the mechanism, how many of it are in use and for how many its range is stated: "Lift-top mechanism, spring assist · 2 in use, range for 2" |
| What it means | result | In a frame of the result's colour: the result in two or three words, "Lift panel is lighter than the spring range, so it would rise a little on its own.", then "Calculated. What will stand on it isn't counted." and, for a mechanism with made-up figures, "The range is made up, as an example: use the one of your maker." |
| Suggestion | library | "Use Lift-top mechanism, light-duty (its range includes 10.2 lb)" as a button, or which range to look for when nothing in the library fits; shown while the result is not green |
| Mounting rules | library part | The rules of the library part, such as "Set back 1 1/2 in from the front edge" |
| What was counted | lifted parts | Each part with its weight and its material, such as "Lift panel: 10.2 lb, typed density" |
| Type a weight | member | A lifted part from a list, a field for what the scales say of one of them, and "Set"; 0 takes the weight from the material again |
| Good to know | result | What the figures rest on and what was left out: an example or not, average densities, references by name, screws, glue and finish, and what will stand on it |

</div>

**Entry and exit.**

- entry: opens when a part with a spring range is inserted in Assembly and no other panel is in use, from "Lift mechanism…" in its right-click menu in the tree, and by a click on its warning in the Joints list
- The suggestion takes the place of every mechanism that lifts the same part, as one step of Undo; where the mounting pattern is another one, the new ones stay where the old ones were, without joints, and the panel says to place and join them again

### SCR-MOTION-01 Motion panel { #scr-motion-01 }

**Kind:** Panel · **Use cases:** [UC-MOTION-03](#uc-motion-03) · **Status:** draft

**Purpose.**

One click for the usual tests, with the plot and the model always showing the same moment.

The studies are kept as what was asked. Their results are worked out again, so after a project is opened the panel offers Run and shows no old result. Nothing that the panel plays is a step of the history; adding, changing or deleting a study is one.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/motion"
@Screen(title: "flying toaster — HackCAD", id: "SCR-MOTION-01", device: .fit, chrome: "none")

VStack(alignment: .leading, spacing: 14) {
  Titled(title: "flying toaster") {
    AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], tab: "Assembly", type: "3D print", units: "mm · 0.01", selected: "Rocker at −6°", hint: "Drag the scrubber to move the model to any moment · Space plays and pauses · Esc closes") tools: {
      AssemblyTools(on: "Motion")
    } left: {
      Label("Assembly tree")
      TreeWidget {
        TreeWidgetItem("Body left") { ProcessChip(process: "print") }
        TreeWidgetItem("Body right") { ProcessChip(process: "print") }
        TreeWidgetItem("N20 motor") { ProcessChip(process: "bought") }
        TreeWidgetItem("Wing mechanism", expanded: true) {
          TreeWidgetItem("Crank") { ProcessChip(process: "print") }
          TreeWidgetItem("Coupler") { ProcessChip(process: "print") }
          TreeWidgetItem("Rocker") { ProcessChip(process: "print") }
        }
      }
      .frame(maxHeight: .infinity)
      Label("Joints")
      VStack(alignment: .leading, spacing: 2) {
        JointRow(mark: "revolute", name: "Crank on N20 motor", detail: "Revolute · Drive 60 rpm")
        JointRow(mark: "revolute", name: "Coupler on Crank", detail: "Revolute · No limit")
        JointRow(mark: "revolute", name: "Rocker on Coupler", detail: "Revolute · No limit")
        JointRow(mark: "revolute", name: "Rocker on Body right", detail: "Revolute · No limit", selected: true)
      }
      .padding(4).frame(maxWidth: .infinity).background(.surface).border(.separator)
    } viewport: {
      ZStack(alignment: .bottom) {
        Viewport(picture: "SCR-MOTION-01/viewport.svg", cube: "shared/cube-iso.svg")
        VStack(alignment: .leading, spacing: 6) {
          HStack(spacing: 8) {
            PushButton("Plot ▾"); Callout(3)
            Text("Rocker on Body right: lowest −21° · highest 22°,"); Text("swings 43°").bold()
            Spacer()
          }
          VStack(spacing: 0) { Image("SCR-MOTION-01/plot.svg").resizable().frame(width: 868, height: 231) }.id("E4")
          HStack(spacing: 8) { Callout(4); Text("Scrubber").font(.caption).foregroundStyle(.secondary) }
        }
        .padding(8).frame(width: 888).background(.surface).border(.separator).cornerRadius(4).id("E3").padding(.bottom, 8)
      }
    } right: {
      VBoxLayout(alignment: .leading, spacing: 11) {
        Text("Motion").bold()
        HStack(spacing: 6) {
          HStack(spacing: 6) { ComboBox(items: ["One turn of Crank on N20 motor", "Test full travel"], currentText: "One turn of Crank on N20 motor").frame(width: 212); PushButton("×") }.id("E9"); Callout(9)
        }
        HStack(spacing: 8) { Text("Quick tests").foregroundStyle(.secondary); Callout(1) }
        VStack(spacing: 5) {
          PushButton("Test full travel").frame(maxWidth: .infinity)
          PushButton("One turn of motor").frame(maxWidth: .infinity)
          PushButton("Press buttons").frame(maxWidth: .infinity)
          PushButton("Custom").frame(maxWidth: .infinity)
        }
        .frame(width: 256).id("E1")
        HStack(spacing: 6) {
          HStack(spacing: 6) { PushButton("▶ Play", default: true); PushButton("Pause"); ComboBox(items: ["0.25×", "0.5×", "1×", "2×", "4×"], currentText: "1×").frame(width: 66) }.id("E2"); Callout(2)
        }
        Separator()
        HStack(spacing: 6) {
          VStack(alignment: .leading, spacing: 6) { CheckBox("Collision check", checked: true); CheckBox("Include reference parts", checked: true) }.id("E5"); Callout(5)
        }
        Separator()
        HStack(spacing: 8) { Text("Results").bold(); Callout(6) }
        VStack(alignment: .leading, spacing: 7) {
          Text("✓ No collisions").bold().foregroundStyle(.green)
          Text("Tight clearances").foregroundStyle(.secondary)
          PushButton("Coupler is 0.8 mm from Body at 151°").frame(maxWidth: .infinity)
          Text("Parts that a joint connects are not compared with each other.")
        }
        .padding(8).frame(maxWidth: .infinity, alignment: .leading).background(.surface).border(.separator).cornerRadius(3).id("E6")
        Spacer()
      }
      .padding(6).frame(maxHeight: .infinity)
    } history: {
      Step(label: "Make links"); Step(label: "Joints"); Step(label: "Drive: N20 motor"); Step(label: "Wing", state: "active"); RollbackBar()
    }
  }
  OtherState(when: "Out of date: the parameter rocker_l was changed after the run", width: 664) {
    HStack(spacing: 8) {
      PushButton("Plot ▾"); Text("Rocker on Body right: lowest −21° · highest 22°, swings 43°"); Spacer()
      PushButton("Run again", default: true).id("E8"); Callout(8)
    }
    Image("SCR-MOTION-01/plot-old.svg").resizable().frame(width: 640, height: 170)
    Text("Something was changed since this run: it shows the model as it was")
  }
  OtherState(when: "A study made with Custom shows its table below the results", width: 664) {
    VStack(alignment: .leading, spacing: 8) {
      HStack(spacing: 8) {
        TableWidget(columns: ["Time (s)", "Crank on N20 motor (°)"], rows: [["0", "0"], ["1", "90"], ["2", "45"]]).frame(width: 300).id("E7"); Callout(7)
      }
      HStack(spacing: 8) { PushButton("Add a time"); PushButton("Add a joint ▾") }
    }
  }
}
.padding(4)
```

**States.**

- state empty: no joint can move → "Nothing can move yet. Add a joint." with Joint
- state clean: → "No collisions" with a check mark, and any tight clearances below it
- state collision: → playback stopped at the first contact, parts outlined in red with hatching; Show all collisions goes on to the end of the movement
- state out of date: → plot greyed with Run again and a line that says so; the scrubber moves the plot's cursor and no longer the model
- state stuck: the mechanism cannot reach the end → "The crank stops at 118°"
- state running: → a line says that it works and that Esc stops it; what was not looked at reads "not checked"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Quick tests | joints | Test full travel, One turn of motor, Press buttons and Custom; a click adds the study to the project and runs it at once |
| Play and speed | study | Play, Pause, and 0.25× to 4× |
| Plot | joint values | Up to six joints, picked in the menu Plot, each with its lowest, highest and range, such as "swings 43°"; the curves carry the names of their joints at the end, and the one from before a change is dashed; in a window too low for curves the ranges stay |
| Scrubber | study time | Under the plot and on the same scale; dragging it moves the model |
| Collision check | member | On by default, with Include reference parts |
| Results | checks | Collisions with parts and time, then tight clearances such as "Camera is 12 mm from Idler end plate at 500 mm", what overlaps before anything moves, what was not checked and why; for Press buttons a line for each switch |
| Custom | member | Of a study made with Custom: a table with the values of each joint over time, where times and joints can be added |
| Run again | study | Appears when a parameter, a joint or a part has changed since the run |
| Studies | project | The studies that are kept with the project, to choose one; a cross deletes the chosen one |

</div>

**Entry and exit.**

- entry: Motion in the Assembly toolbar
- Clicking a result moves the scrubber to its moment
- While the study stands at its start, a part can be dragged by hand, and what is linked goes with it; that is one step to undo

### SCR-MOTION-02 Links and drive { #scr-motion-02 }

**Kind:** Panel · **Use cases:** [UC-MOTION-01](#uc-motion-01), [UC-MOTION-02](#uc-motion-02) · **Status:** draft

**Purpose.**

Everything about how one movement drives another, and the numbers that the firmware needs.

It is a panel in the place of the properties, never a window, so that the parts stay in sight and can be moved while a size is changed.
A motor runs only until it is stopped, and what it did can be undone in one step. Setting a speed is not needed to try a mechanism: the
Turn handle moves any joint that turns or slides.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/motion"
@Screen(title: "camera slider — HackCAD", id: "SCR-MOTION-02", device: .fit, chrome: "none")

struct PopupRow: View {
  var line: String
  var on: Bool = false
  var body: some View { HStack { Text(line); Spacer() }.padding(.horizontal, 10).padding(.vertical, 4).frame(maxWidth: .infinity).border(on ? .blue : .clear, width: on ? 2 : 1) }
}

VStack(alignment: .leading, spacing: 14) {
  Titled(title: "camera slider") {
    AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], tab: "Assembly", type: "3D print", units: "mm · 0.01", selected: "Gear pair", hint: "Drag the Turn handle round to move the parts, or type a value · Esc closes the panel") tools: {
      AssemblyTools(on: "Links ▾")
    } left: {
      Label("Assembly tree")
      TreeWidget {
        TreeWidgetItem("Rail") { ProcessChip(process: "cut") }
        TreeWidgetItem("End plate × 2") { ProcessChip(process: "print") }
        TreeWidgetItem("Carriage") { ProcessChip(process: "print") }
        TreeWidgetItem("Pinion 20T") { ProcessChip(process: "print", on: true) }.selected()
        TreeWidgetItem("Pan gear 60T") { ProcessChip(process: "print") }
        TreeWidgetItem("Pan table") { ProcessChip(process: "print") }
        TreeWidgetItem("Camera envelope · reference")
      }
      .frame(maxHeight: .infinity)
      Label("Joints of the assembly")
      VStack(alignment: .leading, spacing: 2) {
        JointRow(mark: "slider", name: "Carriage on Rail", detail: "Slider · 0 to 500 mm")
        JointRow(mark: "revolute", name: "Pinion 20T on Carriage", detail: "Revolute · No limit")
        JointRow(mark: "revolute", name: "Pan table on Carriage", detail: "Revolute · −45° to 45°")
        JointRow(mark: "cylindrical", name: "Belt drive", detail: "Link · 40 mm per turn")
        JointRow(mark: "revolute", name: "Gear pair", detail: "Link · 3 : 1", selected: true)
      }
      .padding(4).frame(maxWidth: .infinity).background(.surface).border(.separator)
    } viewport: {
      ZStack(alignment: .topLeading) {
        Viewport(picture: "SCR-MOTION-02/viewport.svg", cube: "shared/cube-iso.svg")
        HStack(alignment: .top, spacing: 6) {
          VStack(alignment: .leading, spacing: 0) { PopupRow(line: "Gear pair"); PopupRow(line: "Belt drive"); PopupRow(line: "Belt between two joints"); PopupRow(line: "Lead screw"); PopupRow(line: "Rack and pinion"); Separator(); PopupRow(line: "Motor") }
            .frame(width: 140).background(.surface).border(.separator).id("E1")
          Callout(1)
        }
        .padding(.leading, 33)
        HStack(alignment: .top, spacing: 6) {
          VStack(alignment: .leading, spacing: 0) { PopupRow(line: "Drive this gear  ▸", on: true) }.frame(width: 140).background(.surface).border(.separator)
          VStack(alignment: .leading, spacing: 6) {
            VStack(spacing: 0) { PopupRow(line: "NEMA 17", on: true); PopupRow(line: "N20 motor") }.frame(width: 160)
            PopupRow(line: "Room to move  ▸ ± 1.5 mm")
            PopupRow(line: "On the side of the gear")
          }
          .padding(6).frame(width: 176).background(.surface).border(.separator)
          Callout(7)
        }
        .id("E7").padding(.leading, 330).padding(.top, 430)
      }
    } right: {
      VBoxLayout(alignment: .leading, spacing: 11) {
        HStack(spacing: 8) { Text("Gear pair").bold(); Callout(2) }
        VStack(alignment: .leading, spacing: 6) {
          FormLayout {
            FormRow("Driver") { ComboBox(items: ["Pinion 20T on Carriage"], currentText: "Pinion 20T on Carriage").frame(width: 170) }
            FormRow("Driven") { ComboBox(items: ["Pan table on Carriage"], currentText: "Pan table on Carriage").frame(width: 170) }
            FormRow("Driver teeth") { LineEdit("20").frame(width: 80) }
            FormRow("Driven teeth") { LineEdit("60").frame(width: 80) }
            FormRow("Ratio") { Text("3 : 1") }
          }
          CheckBox("Reverse direction")
        }
        .id("E2")
        HStack(spacing: 6) { PushButton("Check mesh").id("E6"); Callout(6); PushButton("Change the gears"); PushButton("Drive a gear") }
        Text("✓ No tooth collisions in a full turn").foregroundStyle(.green)
        Separator()
        HStack(spacing: 8) { Text("For the firmware").bold(); Callout(3) }
        VStack(alignment: .leading, spacing: 6) {
          Text("26.67 steps per degree").bold()
          HStack(spacing: 6) { Label("Steps per turn"); LineEdit("200").frame(width: 80) }
          HStack(spacing: 6) { Label("Microstepping"); ComboBox(items: ["1/8", "1/16", "1/32"], currentText: "1/16").frame(width: 80) }
        }
        .id("E3")
        Separator()
        HStack(spacing: 8) { Text("Drive").bold(); Callout(4) }
        VStack(alignment: .leading, spacing: 8) {
          PushButton("Delete motor")
          HStack(spacing: 6) { Label("Speed").frame(width: 50); LineEdit("60 rpm").frame(width: 90); Text("from the part").foregroundStyle(.secondary); PushButton("Run") }
          HStack(spacing: 6) { Label("Turn").frame(width: 50); Dial(value: 45, maximum: 360, notchesVisible: true); LineEdit("45°").frame(width: 70) }
        }
        .id("E4")
        PushButton("Delete link")
        Spacer()
        PanelEnd()
      }
      .padding(6).frame(maxHeight: .infinity)
    } history: {
      Step(label: "Carriage"); Step(label: "Belt drive"); Step(label: "Gear pair", state: "active"); Step(label: "Pan table"); RollbackBar()
    }
  }
  HStack(alignment: .top, spacing: 16) {
    OtherState(when: "A lead screw link with several screws (cast side plate project)", width: 640) {
      HStack(alignment: .top, spacing: 14) {
        Image("SCR-MOTION-02/screws.svg").frame(width: 330, height: 200)
        VStack(alignment: .leading, spacing: 9) {
          Text("Lead screw").bold()
          Text("Driver: left screw · Together with right screw"); Text("8 mm per turn")
          HStack(spacing: 6) { PushButton("Drive together ▾").id("E5"); Callout(5) }
          Separator()
          Text("For the firmware").bold(); Text("400.00 steps per mm")
        }
        .frame(maxWidth: .infinity)
      }
    }
    OtherState(when: "A motor dragged near the end of a rail", width: 764) {
      HStack(alignment: .top, spacing: 14) {
        Image("SCR-MOTION-02/snap.svg").resizable().frame(width: 416, height: 200)
        VStack(alignment: .leading, spacing: 9) {
          HStack(spacing: 8) { Text("NEMA 17").bold(); Callout(8) }
          HStack(spacing: 8) { Label("Belt side"); RadioButton("Front"); RadioButton("Back", checked: true) }
          HStack(spacing: 8) { Label("From the rail end"); LineEdit("32 mm").frame(width: 84) }
          HStack(spacing: 8) { Label("From the rail centre"); LineEdit("64 mm").frame(width: 84) }
          CheckBox("Add pulley GT2 20T", checked: true)
        }
        .frame(maxWidth: .infinity)
      }
      .id("E8")
    }
    OtherState(when: "A link with a real belt", width: 300) {
      VStack(alignment: .leading, spacing: 9) {
        HStack(spacing: 8) { Text("Belt drive").bold(); Callout(9) }
        VStack(alignment: .leading, spacing: 9) { Text("The belt is 1370 mm long. Buy 1450 mm."); PushButton("Change the belt") }.id("E9")
      }
    }
  }
}
.padding(4)
```

**States.**

- state linked: → details as above
- state incomplete: a linked joint was deleted → red triangle with "Repair" or "Delete link", and nothing to drive
- state loop: the new link would fight another → "This joint is already driven by Belt drive." and it is not added
- state running: a motor runs → "Stop" in place of "Run", the parts move in the view, and Esc or a limit ends it where it stands, as one step of undo
- state stopped: the parts cannot move further → the handle stops there and a line names the joint and its limit

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Links menu | while a joint turns or slides | "Gear pair", "Belt drive", which opens DLG-MOTION-02, "Belt between two joints", "Lead screw", "Rack and pinion", and "Motor", which drives a joint without a link |
| Link details | link | "Driver" and "Driven" as lists of the joints that fit, the sizes that the kind needs, such as "Belt pitch" and "Driver teeth", "Ratio", and "Reverse direction" |
| For the firmware | link | "80.00 steps per mm" or per degree, with "Steps per turn" of the motor and "Microstepping" |
| Drive | link or joint | "Add a motor" or "Delete motor"; the speed of a motor, such as 60 rpm, "from the part" or typed, with "Run"; and a Turn handle to move the joint by hand |
| Drive together | driver of a link | Ties more joints, such as the second screw of a gantry, to one motion |
| Check mesh | gear link | "Check mesh" looks at one full turn and says "No tooth collisions in a full turn." or where teeth run into each other or lose contact; a change of the gears marks the result as out of date; "Change the gears" opens DLG-MOTION-01 |
| Drive this gear | gear's right-click menu, or "Drive a gear" at the link | The motors of the library that turn, "Room to move" for the length of the slots, ± 1.5 mm by default, and "On the side of the gear"; one click adds the motor, its holes, the bore of the gear and the drive |
| Rail-end snap | motor put down near the end of a rail, or "Set beside a rail end…" in its menu in the tree | "Belt side" with "Front" or "Back", "From the rail end" and "From the rail centre", which can be typed or dragged in the view, and "Add pulley GT2 20T" |
| Belt | link with a real belt | "The belt is 1370 mm long. Buy 1450 mm." with what is wrong with it now, and "Change the belt", which opens DLG-MOTION-02 |

</div>

**Entry and exit.**

- entry: click a link in the Joints list, Drive joint in the menu of a joint there, or the Links menu
- A new link is added by OK, and the panel stays open to try it; a change of a link that is there counts at once, each as one step of undo
- The Turn handle goes round as often as wanted; on a joint that slides one turn moves the part 10 mm (1/2 in)

## UX requirements

### UXR-MOTION-001 One mechanism, one place { #uxr-motion-001 }

Members should never make a gear in one workspace and link it again in another.

| | Statement |
|---|---|
| C1 | A tool that makes something that moves MUST also make its joints, links and drive, in one step that can be undone. |
| C2 | Terms such as module, pressure angle and backlash MUST stay under More, each with an explanation of one sentence. |
| V1 | After making a gear pair in Model, open Assembly: nothing is left to set up. |

### UXR-MOTION-002 Playback and plots stay usable without animation or colour { #uxr-motion-002 }

Applies to the motion study and the CAM simulation alike.

| | Statement |
|---|---|
| C1 | With the system's reduce-motion setting on, playback MUST move in steps, and nothing MUST start to move on its own. |
| C2 | Several plotted lines MUST differ in line style as well as colour, and each MUST be labelled at its end. |
| V1 | Turn on reduced motion and play a study; print a plot with three lines in black and white and tell them apart. |
