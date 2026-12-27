# Parameters panel, variants

## Use cases

### UC-PARAM-01 Change one value and let the model follow { #uc-param-01 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-PARAM-01](#scr-param-01), [SCR-PARAM-02](#scr-param-02), [DLG-PARAM-02](#dlg-param-02) | [FL-PARAM-02](#fl-param-02) |

**Serves.** [F-PRM-1](../definition/features/prm.md#f-prm-1-named-parameters-and-name-fields), [F-PRM-2](../definition/features/prm.md#f-prm-2-parameter-scopes-and-sets) · **Satisfies.** F-PRM-1.AC1, F-PRM-1.AC2, F-PRM-1.AC6, F-PRM-1.AC7, F-PRM-2.AC1, F-PRM-2.AC2, F-PRM-2.AC3

**Goal.** Set the sizes a project depends on, and change them later in one place.

**Preconditions.**

1. A project is open.

**Trigger.** The member clicks Parameters on the toolbar.

**Main success scenario.**

1. Click + Add, type travel and 500, then press Enter. The next empty row is ready (SCR-PARAM-01).
2. Add rail_len with the formula travel + 100. The row shows 600.
3. Later, change travel to 1000. Every use updates, and the status bar says how long the rebuild took.
4. Hover travel to see where it is used; click a use to go there.

**Alternatives and exceptions.**

- **2a** the formula loops back → the field stays open and names the loop: "a → b → a".
- **3a** a printer or material value is clicked → it is read-only; a stock value links to its stock, where it can be changed, and the link of a printer value is off for now.
- **4a** a parameter in use is deleted → DLG-PARAM-02 asks what replaces it.
- **3b** the new value breaks a feature → the value is kept, and that feature turns red in the history.

**Postconditions and record.** The value is stored once, and every dimension, distance and count that names it has changed.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-PARAM-02 Name a number while typing it { #uc-param-02 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-PARAM-02](#scr-param-02), [DLG-PARAM-01](#dlg-param-01), [SCR-SKETCH-04](sketch.md#scr-sketch-04) | [FL-PARAM-01](#fl-param-01) |

**Serves.** [F-PRM-1](../definition/features/prm.md#f-prm-1-named-parameters-and-name-fields) · **Satisfies.** F-PRM-1.AC3

**Goal.** Turn a number into a named value without leaving the drawing.

**Preconditions.**

1. A value field is open, or a dimension exists.

**Trigger.** The member types = in the field.

**Main success scenario.**

1. A list shows the existing parameters with their values and narrows as the name is typed (SCR-PARAM-02).
2. Type a name that does not exist, =r_side, and press Enter. A small row asks "r_side is new. Value?" (DLG-PARAM-01).
3. Type 8 and press Enter. The parameter is created and the dimension reads r_side = R8 in purple.
4. For an existing dimension, right-click it ▸ Make parameter; the name is suggested from its label.
5. For several equal dimensions, select them ▸ right-click ▸ Use one parameter.

**Alternatives and exceptions.**

- **2a** the name is not allowed → the field says why and suggests one that is.
- **2b** Esc at the question → nothing is created, and the field returns to its text.
- **5a** the dimensions differ → Use one parameter is grey, with "These sizes aren't equal: 8 and 10".

**Postconditions and record.** The parameter is in the Parameters panel and drives the dimension.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-PARAM-03 Copy a set of parameters to another project { #uc-param-03 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-PARAM-01](#scr-param-01), [DLG-PARAM-03](#dlg-param-03) | [FL-PARAM-03](#fl-param-03) |

**Serves.** [F-PRM-2](../definition/features/prm.md#f-prm-2-parameter-scopes-and-sets) · **Satisfies.** F-PRM-2.AC4

**Goal.** Reuse a system's sizes in a second project.

**Preconditions.**

1. One project holds the parameters, for example in a group named Gridfinity.

**Trigger.** The member opens the group's menu in the Parameters panel.

**Main success scenario.**

1. Choose Copy set. The set is on the clipboard.
2. Open the other project and choose Paste set in its Parameters panel.
3. Check the list of what will be added, and settle any name that exists already (DLG-PARAM-03).

**Alternatives and exceptions.**

- **2a** the clipboard holds no set → Paste set stays on, and a red line below the list says "This isn't a set of parameters"; nothing is added.
- T1 — the member wants the Gridfinity sizes and has no project that holds them → Add the Gridfinity set… in the panel's menu shows the built-in set in the same list (DLG-PARAM-03).

**Postconditions and record.** The second project has its own copies. Changing one project does not change the other.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-PARAM-04 Build and export a family of sizes { #uc-param-04 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-PARAM-03](#scr-param-03), [DLG-PARAM-04](#dlg-param-04) | [FL-PARAM-04](#fl-param-04) |

**Serves.** [F-PRM-3](../definition/features/prm.md#f-prm-3-design-tables-variants-and-configurator) · **Satisfies.** F-PRM-3.AC1, F-PRM-3.AC2, F-PRM-3.AC3, F-PRM-3.AC4

**Goal.** Define the sizes needed, check them and export them all.

**Preconditions.**

1. The part's main sizes are parameters.

**Trigger.** The member clicks Parameters ▸ Variants.

**Main success scenario.**

1. Tick the parameters that vary; each becomes a column (SCR-PARAM-03).
2. Add a row per variant: a name, its values and a quantity. A thumbnail appears in each row.
3. Click a row. The model changes to those sizes at once.
4. Click Show all. Every variant is shown side by side, and one that fails has a red warning.
5. Choose Export ▸ Batch, pick 3MF, and build the name with the parameter buttons (DLG-PARAM-04).
6. Tick Include baseplate and click Export.

**Alternatives and exceptions.**

- **4a** a variant cannot be built → its row and its place in the view show the reason; the others are unaffected.
- **5a** two variants would get the same file name → Export is disabled and both rows are named.
- **6a** a variant fails → its file is skipped, the rest are written, and the result lists it.

**Postconditions and record.** One file per variant and one for the baseplate are in the chosen folder. The model is at the sizes it had.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-PARAM-05 Let a switch turn a feature on or off { #uc-param-05 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-PARAM-04](#scr-param-04), [SCR-PARAM-01](#scr-param-01) | [FL-PARAM-05](#fl-param-05) |

**Serves.** [F-PRM-4](../definition/features/prm.md#f-prm-4-conditional-features) · **Satisfies.** F-PRM-4.AC1, F-PRM-4.AC2, F-PRM-4.AC3

**Goal.** Make the magnet holes optional.

**Preconditions.**

1. The yes/no parameter magnets and the hole pattern exist.

**Trigger.** The member opens the pattern's panel, or right-clicks the feature ▸ Only when.

**Main success scenario.**

1. In the Condition row choose magnets = yes (SCR-PARAM-04).
2. In the Parameters panel switch magnets to no. The holes disappear, and the feature is greyed in the history.
3. Hover the greyed step to read its condition.

**Alternatives and exceptions.**

- **1a** there is no yes/no parameter yet → the row offers New yes/no parameter.

**Postconditions and record.** One switch adds and removes the holes.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

## Flows

### FL-PARAM-01 What typing a name in a value field does { #fl-param-01 }

Use case [UC-PARAM-02](#uc-param-02) · screens [SCR-PARAM-02](#scr-param-02), [DLG-PARAM-01](#dlg-param-01), [SCR-SKETCH-04](sketch.md#scr-sketch-04)

**Flow chart.**

```mermaid
flowchart TD
  N1(["= or a name is typed"])
  N2["List matching parameters with their values"]
  N3{"Enter: do all the names exist?"}
  N4{"Is the new name allowed?"}
  N5["Ask for its value"]
  N6{"Does the formula loop or mix kinds?"}
  N7["Set the value; show it in purple"]
  N8(["The field is driven by the parameter"]):::done
  N9["Explain under the field; keep the text"]
  N10(["The field stays open, nothing changed"]):::done
  N1 --> N2
  N2 --> N3
  N3 -- "yes" --> N6
  N3 -- "no" --> N4
  N4 -- "yes" --> N5
  N4 -- "no" --> N9
  N5 --> N6
  N6 -- "yes" --> N9
  N6 -- "no" --> N7
  N7 --> N8
  N9 --> N10
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** The text is never thrown away: whatever goes wrong, the member corrects it where it stands.

### FL-PARAM-02 Change one value and let the model follow { #fl-param-02 }

Use case [UC-PARAM-01](#uc-param-01) · screens [SCR-PARAM-01](#scr-param-01), [SCR-PARAM-02](#scr-param-02), [DLG-PARAM-02](#dlg-param-02)

**Flow chart.**

```mermaid
flowchart TD
  N1(["The member clicks Parameters on the toolbar"])
  N2["Click + Add, type travel and 500, then press Enter. The next empty row is…"]
  N3["Add rail_len with the formula travel + 100. The row shows 600"]
  N4{"the formula loops back?"}
  N5["Later, change travel to 1000. Every use updates, and the status bar says how…"]
  N6{"a printer or material value is clicked?"}
  N7{"the new value breaks a feature?"}
  N8["Hover travel to see where it is used; click a use to go there"]
  N9{"a parameter in use is deleted?"}
  N10(["The value is stored once, and every dimension, distance and count that names…"]):::done
  N11(["the field stays open and names the loop: 'a → b → a'"]):::done
  N12(["it is read-only; a stock value links to its stock, the link of a printer value is off for now"]):::done
  N13(["the value is kept, and that feature turns red in the history"]):::done
  N14(["DLG-PARAM-02 asks what replaces it"]):::done
  N1 --> N2
  N2 --> N3
  N3 --> N4
  N4 -- "yes" --> N11
  N4 -- "no" --> N5
  N5 --> N6
  N6 -- "yes" --> N12
  N6 -- "no" --> N7
  N7 -- "yes" --> N13
  N7 -- "no" --> N8
  N8 --> N9
  N9 -- "yes" --> N14
  N9 -- "no" --> N10
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** _Timing, concurrency, what happens when the app is closed mid-task._

### FL-PARAM-03 Copy a set of parameters to another project { #fl-param-03 }

Use case [UC-PARAM-03](#uc-param-03) · screens [SCR-PARAM-01](#scr-param-01), [DLG-PARAM-03](#dlg-param-03)

**Flow chart.**

```mermaid
flowchart TD
  N1(["The member opens the group's menu in the Parameters panel"])
  N2["Choose Copy set. The set is on the clipboard"]
  N3["Open the other project and choose Paste set in its Parameters panel"]
  N4{"the clipboard holds no set?"}
  N5["Check the list of what will be added, and settle any name that exists already…"]
  N6(["The second project has its own copies. Changing one project does not change…"]):::done
  N7(["Paste set stays on, and a red line below the list says 'This isn't a set of…"]):::done
  N1 --> N2
  N2 --> N3
  N3 --> N4
  N4 -- "yes" --> N7
  N4 -- "no" --> N5
  N5 --> N6
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** _Timing, concurrency, what happens when the app is closed mid-task._

### FL-PARAM-04 Build and export a family of sizes { #fl-param-04 }

Use case [UC-PARAM-04](#uc-param-04) · screens [SCR-PARAM-03](#scr-param-03), [DLG-PARAM-04](#dlg-param-04)

**Flow chart.**

```mermaid
flowchart TD
  N1(["The member clicks Parameters ▸ Variants"])
  N2["Tick the parameters that vary; each becomes a column (SCR-PARAM-03)"]
  N3["Add a row per variant: a name, its values and a quantity. A thumbnail appears…"]
  N4["Click a row. The model changes to those sizes"]
  N5["Click Show all. Every variant is shown side by side, and one that fails has a…"]
  N6{"a variant cannot be built?"}
  N7["Choose Export ▸ Batch, pick 3MF, and build the name with the parameter…"]
  N8{"two variants would get the same file name?"}
  N9["Tick Include baseplate and click Export"]
  N10{"a variant fails?"}
  N11(["One file per variant and one for the baseplate are in the chosen folder. The…"]):::done
  N12(["its row and its place in the view show the reason; the others are unaffected"]):::done
  N13(["Export is disabled and both rows are named"]):::done
  N14(["its file is skipped, the rest are written, and the result lists it"]):::done
  N1 --> N2
  N2 --> N3
  N3 --> N4
  N4 --> N5
  N5 --> N6
  N6 -- "yes" --> N12
  N6 -- "no" --> N7
  N7 --> N8
  N8 -- "yes" --> N13
  N8 -- "no" --> N9
  N9 --> N10
  N10 -- "yes" --> N14
  N10 -- "no" --> N11
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** _Timing, concurrency, what happens when the app is closed mid-task._

### FL-PARAM-05 Let a switch turn a feature on or off { #fl-param-05 }

Use case [UC-PARAM-05](#uc-param-05) · screens [SCR-PARAM-04](#scr-param-04), [SCR-PARAM-01](#scr-param-01)

**Flow chart.**

```mermaid
flowchart TD
  N1(["The member opens the pattern's panel, or right-clicks the feature ▸ Only when"])
  N2["In the Condition row choose magnets = yes (SCR-PARAM-04)"]
  N3{"there is no yes/no parameter yet?"}
  N4["In the Parameters panel switch magnets to no. The holes disappear, and the…"]
  N5["Hover the greyed step to read its condition"]
  N6(["One switch adds and removes the holes"]):::done
  N7(["the row offers New yes/no parameter"]):::done
  N1 --> N2
  N2 --> N3
  N3 -- "yes" --> N7
  N3 -- "no" --> N4
  N4 --> N5
  N5 --> N6
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** _Timing, concurrency, what happens when the app is closed mid-task._

## Screens

### DLG-PARAM-01 New parameter { #dlg-param-01 }

**Kind:** — · **Use cases:** [UC-PARAM-02](#uc-param-02) · **Status:** draft

**Purpose.** The small question that turns an unknown name into a parameter without leaving the field.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/param"
@Screen(title: "New parameter", id: "DLG-PARAM-01", device: .fit, chrome: "none")

HBoxLayout(alignment: .top, spacing: 28) {
  VStack(alignment: .leading, spacing: 10) {
    Text("A new name typed in a value field").foregroundStyle(.secondary)
    HStack(spacing: 8) { Label("Radius:").frame(width: 60); LineEdit("=r_side").frame(width: 230) }
    HStack(spacing: 8) {
      Label("").frame(width: 60)
      Popup(width: 310, edge: .blue) {
        HStack(spacing: 8) { Text("r_side is new. Value?").bold().id("E1"); Callout(1) }
        HStack(spacing: 8) { Label("Value:").frame(width: 46); LineEdit("6 mm").state(.focused).frame(width: 150).id("E2"); Callout(2) }
        HStack(spacing: 8) { Spacer(); HStack(spacing: 8) { PushButton("Cancel"); PushButton("Create", default: true) }.id("E4"); Callout(4) }
      }
    }
  }
  .frame(width: 400)
  VStack(alignment: .leading, spacing: 10) {
    Text("Make parameter, on a size that has a label").foregroundStyle(.secondary)
    HStack(spacing: 8) { Label("Corner radius:").frame(width: 84); LineEdit("6 mm").frame(width: 206) }
    HStack(spacing: 8) {
      Label("").frame(width: 84)
      Popup(width: 310, edge: .blue) {
        HStack(spacing: 8) { Label("Name:").frame(width: 46); LineEdit("corner_radius").state(.focused).frame(width: 150).id("E3"); Callout(3) }
        HStack(spacing: 8) { Label("Value:").frame(width: 46); Text("6 mm") }
        HStack(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("Create", default: true) }
      }
    }
  }
  .frame(width: 410)
}
.padding(16)
```

**States.**

- state name taken: → "wall exists already (2 mm)", with Use it and Pick another name; Use it is disabled with the reason when that is another kind of value
- state name not allowed: → what is wrong, with a suggestion: "A name starts with a letter A to Z. You could use walls"
- state several new names: the formula has more than one → one row per name

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Question | "r_side is new. Value?" | directly under the value field |
| Value field | pre-filled with the size the field had before | accepts a number, a unit or a formula; for Make parameter it is a text, because the size does not change, with "3 sizes will use it" below it when there are several |
| Name field | shown for Make parameter: the suggested name, such as corner_radius from "Corner radius" | editable |
| Create and Cancel | fixed labels | Create is the default; Cancel returns to the field; without a value or a name it says "Give r_side a value first" or "Give it a name first" |

</div>

**Entry and exit.**

- Enter creates and accepts the field; Esc returns to the field unchanged

### DLG-PARAM-02 Delete a parameter in use { #dlg-param-02 }

**Kind:** — · **Use cases:** [UC-PARAM-01](#uc-param-01) · **Status:** draft

**Purpose.** The question before a parameter in use is deleted. The first choice never changes the model.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
@Screen(title: "Delete a parameter in use", id: "DLG-PARAM-02", device: .fit, chrome: "windows", window: "dialog")

VBoxLayout(alignment: .leading, spacing: 14) {
  HStack(spacing: 8) { Text("wall is used in 10 places. What should replace it?").bold().id("E1"); Callout(1) }
  VStack(alignment: .leading, spacing: 10) {
    HStack(spacing: 8) { HStack(spacing: 8) { RadioButton("Its value now", checked: true).state(.focused); Text("2 mm, as a plain number").foregroundStyle(.secondary) }.id("E2"); Callout(2) }
    HStack(spacing: 8) { HStack(spacing: 8) { RadioButton("Another parameter"); ComboBox(items: ["fit_slip   0.2 mm", "lid_h   12 mm"], currentText: "").frame(width: 180) }.id("E3"); Callout(3) }
  }
  HStack(spacing: 8) { Text("▸ Places (10)").id("E4"); Callout(4) }
  HStack(spacing: 8) { Spacer(); HStack(spacing: 8) { PushButton("Cancel"); PushButton("Replace and delete", default: true) }.id("E5"); Callout(5) }
}
.padding(16).frame(width: 480)
```

**States.**

- state not in use: → the dialog does not open; the parameter is deleted at once
- state no other parameter: → E3 is disabled with "No other length to use"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Question | "wall is used in 10 places. What should replace it?" | names the parameter and the count |
| Its value now | "2 mm, as a plain number" | the first choice and the default |
| Another parameter | a list of parameters of the same kind, without those that would make a circle | enabled when one is picked |
| Places list | each use | collapsed; a click highlights the use |
| Replace and delete, Cancel | fixed labels | the first deletes the parameter and puts the choice in its place |

</div>

**Entry and exit.**

- entry: Delete on a row that is in use
- one undo restores the parameter and every use

### DLG-PARAM-03 Paste a parameter set { #dlg-param-03 }

**Kind:** — · **Use cases:** [UC-PARAM-03](#uc-param-03) · **Status:** draft

**Purpose.** The preview of a pasted set, where clashes of names are settled before anything is added.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
@Screen(title: "Paste a parameter set", id: "DLG-PARAM-03", device: .fit, chrome: "windows", window: "dialog")

VBoxLayout(alignment: .leading, spacing: 12) {
  HStack(spacing: 8) { Text("Add 2 parameters from Gridfinity").bold().id("E1"); Callout(1) }
  VStack(alignment: .leading, spacing: 8) {
    HStack(spacing: 8) { Text("Name").bold().frame(width: 100, alignment: .leading); Text("Value").bold() }
    Divider()
    VStack(alignment: .leading, spacing: 10) {
      HStack(spacing: 8) {
        Text("grid").frame(width: 100, alignment: .leading); Text("42").frame(width: 50, alignment: .leading)
        Text("Yours is 25 mm").foregroundStyle(.secondary)
      }
      HStack(spacing: 8) {
        VStack(alignment: .leading, spacing: 4) {
          RadioButton("Keep mine", checked: true)
          RadioButton("Use theirs")
          HStack(spacing: 8) { RadioButton("Add as a new name"); LineEdit("grid_2").frame(width: 200) }
        }.padding(.leading, 16).id("E3"); Callout(3)
      }
      HStack(spacing: 8) { Text("height_unit").frame(width: 100, alignment: .leading); Text("7").frame(width: 50, alignment: .leading); Callout(2) }
    }
    .id("E2")
  }
  .padding(10).background(.surface).border(.separator)
  HStack(spacing: 8) { Label("Group:"); LineEdit("Gridfinity").frame(width: 200).id("E4"); Callout(4) }
  HStack(spacing: 8) { Spacer(); HStack(spacing: 8) { PushButton("Cancel"); PushButton("Add", default: true) }.id("E5"); Callout(5) }
}
.padding(16).frame(width: 600)
```

**States.**

- state missing name: a formula uses a name that is in neither project → a line below the rows says "Needs wall; it will be added as the number 1.2"
- state same already: every name and value exists → "You already have all of these"; Add is disabled
- state clash: the project has the name with another value → the row says "Yours is 25 mm"; grid_2 is suggested as the new name
- state own name: a formula uses a name that the project has and the set does not bring → a line below the rows says "Uses the wall of this project"
- state not here: a formula uses a value of a printer or stock that the project does not have → a line below the rows says "printer.slip is not in this project; formulas get its value 0.2 mm instead"
- state refused: the set cannot be added with these choices → the reason is above the buttons; Add is disabled

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Heading | "Add 4 parameters from Gridfinity" | the set's name and count |
| Rows | each name with its value | in the order of the set |
| Choice on a clash | Keep mine · Use theirs · Add as a new name, below each other, with a field for the new name | shown below a name that already exists with another value; Keep mine is selected |
| Group | the group the parameters go into | pre-filled with the set's name |
| Add and Cancel | fixed labels | Add brings in the whole set at once |

</div>

**Entry and exit.**

- entry: Paste set in SCR-PARAM-01, or Add the Gridfinity set… in its menu, which brings the built-in set

### DLG-PARAM-04 Batch export { #dlg-param-04 }

**Kind:** — · **Use cases:** [UC-PARAM-04](#uc-param-04) · **Status:** draft

**Purpose.** Batch export belongs to variants, so its window is described here; single-part export is in the EXPORT area.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
@Screen(title: "Batch export", id: "DLG-PARAM-04", device: .fit, chrome: "windows", window: "dialog")

VBoxLayout(alignment: .leading, spacing: 12) {
  HStack(spacing: 8) { Label("Format:").frame(width: 60); HStack(spacing: 12) { RadioButton("3MF", checked: true); RadioButton("STL") }.id("E1"); Callout(1) }
  HStack(spacing: 8) { Label("").frame(width: 60); HStack(spacing: 6) { PushButton("{units_x}"); PushButton("{units_y}"); PushButton("{units_h}"); PushButton("{dividers}"); PushButton("{magnets}") }.id("E2"); Callout(2) }
  HStack(spacing: 8) { Label("Name:").frame(width: 60); LineEdit("bin-{units_x}x{units_y}x{units_h}").state(.focused).frame(width: 400).id("E3"); Callout(3) }
  HStack(spacing: 8) { Label("").frame(width: 60); HStack(spacing: 8) { CheckBox("Include baseplate", checked: true); LineEdit("baseplate-{plate_x}x{plate_y}").frame(width: 260) }.id("E4"); Callout(4) }
  HStack(alignment: .top, spacing: 8) {
    Label("Files:").frame(width: 60)
    ListWidget {
      ListWidgetItem("bin-1x1x3.3mf")
      ListWidgetItem("bin-2x1x3.3mf")
      ListWidgetItem("bin-3x1x6.3mf")
      ListWidgetItem("bin-3x2x6.3mf")
      ListWidgetItem("baseplate-3x2.3mf")
    }
    .frame(width: 400).id("E5")
    Callout(5)
  }
  HStack(spacing: 8) { Label("Folder:").frame(width: 60); HStack(spacing: 8) { LineEdit("Documents/HackCAD/prints").frame(width: 310); PushButton("Browse") }.id("E6"); Callout(6) }
  HStack(spacing: 8) { Spacer(); PushButton("Export 5 files", default: true).id("E7"); Callout(7) }
}
.padding(16).frame(width: 600)
```

**States.**

- state unknown name: → "There is no parameter called units_w" under the field; Export is disabled
- state same name twice: → both rows are red with "Screws and Bits would overwrite each other"; Export is disabled
- state files exist: → "2 of these files exist already", with Replace and Cancel
- state working: → a progress bar with the variant's name and "2 of 5", and Cancel; while the model is still being rebuilt, "Waiting for the model to be rebuilt…"
- state finished: → "5 files written", with Show in folder; failed variants are listed with their reason

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Format | 3MF or STL | remembers the last choice |
| Parameter buttons | one per varied parameter, such as {units_x} | above the name field; a click inserts the name at the cursor |
| Name field | a pattern such as bin-{units_x}x{units_y}x{units_h} | the extension is added by the format |
| Include rows | one tick per other part, such as "Include baseplate", each with its own name field | off by default; the part's name is shown as the project writes it |
| File list | the name each variant will get | updates while typing |
| Folder | the last used folder | Browse opens the system dialog |
| Export button | "Export 5 files" | counts the files |

</div>

**Entry and exit.**

- entry: File ▸ Batch export…, the search ("Batch export", also found as Variants, Design table or Sizes), or the Export ▸ Batch link in SCR-PARAM-03
- Cancel while working keeps the files already written and says which they are: "Stopped; these files are kept: …"; no file is left half-written

### SCR-PARAM-01 Parameters panel { #scr-param-01 }

**Kind:** — · **Use cases:** [UC-PARAM-01](#uc-param-01), [UC-PARAM-03](#uc-param-03), [UC-PARAM-05](#uc-param-05) · **Status:** draft

**Purpose.**

The table of every named value the project can use, with the ones it owns at the top.

Built so far (#22, #23): everything but the Variants tab, which is disabled and says that variants come in a later version, and the link to the printer profile, which is disabled until a profile has a place of its own. The link to a stock works since #73.

A row with a wrong formula says why on Enter or on leaving it, not at every key, so a beginner is not told off in the middle of a word.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/param"
@Screen(title: "bit-bins — HackCAD", id: "SCR-PARAM-01", device: .wide)

AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", units: "mm · 0.01 · printer: Prusa MK4", hint: "Type a name and value · formulas can use other parameters") tools: {
  PrintTools(active: "Parameters")
} left: {
  Label("Model tree")
  TabWidget(selection: "Parts") {
    Tab("Parts") {
      TreeWidget {
        TreeWidgetItem("Baseplate") { ProcessChip(process: "print") }
        TreeWidgetItem("Bin") { ProcessChip(process: "print") }
      }
    }
    Tab("Sketches") { Label("") }
  }
  .frame(maxHeight: .infinity)
  Label("Library")
  ListWidget { ListWidgetItem("Hardware"); ListWidgetItem("Printer parts"); ListWidgetItem("Storage") }
} viewport: {
  ZStack(alignment: .topLeading) {
    Viewport(picture: "SCR-PARAM-01/viewport.svg", cube: "shared/cube-iso.svg")
    At(x: 12, y: 12) { FloatPanel(width: 676) {
      HStack(spacing: 8) {
        Text("Parameters").font(.headline)
        TabBar(items: ["Values", "Variants"], selection: "Values").id("E8"); Callout(8)
        Spacer()
        LineEdit(placeholderText: "Find a parameter").frame(width: 170).id("E7"); Callout(7)
        PushButton("+ Add").id("E1"); Callout(1)
      }
      VStack(alignment: .leading, spacing: 0) {
        HStack(spacing: 8) {
          Text("Name").bold().frame(width: 150, alignment: .leading)
          Text("Value").bold().frame(width: 160, alignment: .leading)
          Text("Result").bold().frame(width: 218, alignment: .leading)
          Text("Uses").bold().frame(width: 40, alignment: .leading)
        }
        .padding(.vertical, 4)
        Divider()
        HStack(spacing: 8) { ScopeHead(name: "Project").id("E4"); Callout(4) }
        HStack(spacing: 8) { Text("▾ System").padding(.leading, 16).id("E5"); Callout(5) }
        ParamRow(name: "grid", value: "42", result: "42 mm", uses: "6")
        ParamRow(name: "unit_h", value: "7", result: "7 mm", uses: "3")
        ParamRow(name: "plate_x", value: "3", result: "3", uses: "2")
        ParamRow(name: "plate_y", value: "2", result: "2", uses: "2")
        Text("▾ Bin").padding(.leading, 16)
        ParamRow(name: "units_x", value: "2", result: "2", uses: "4")
        ParamRow(name: "units_y", value: "1", result: "1", uses: "4")
        ParamRow(name: "units_h", value: "3", result: "3", uses: "2")
        HStack(spacing: 8) { ParamRow(name: "wall", value: "1.2", result: "1.2 mm", uses: "10", editing: true).id("E2"); Callout(2) }
        ParamRow(name: "dividers", value: "1", result: "1", uses: "1")
        HStack(spacing: 8) { ParamRow(name: "magnets", value: "Yes", result: "Yes", uses: "1", yesno: true).id("E3"); Callout(3) }
        ScopeHead(name: "Bin")
        ParamRow(name: "inner_w", value: "units_x * grid - 2 * wall", result: "81.6 mm", uses: "2")
        ScopeHead(name: "Printer", locked: true)
        ParamRow(name: "printer.slip", value: "0.2", result: "0.2 mm", uses: "1", locked: true) { Link("From Prusa MK4", destination: "#").id("E6"); Callout(6) }
        ParamRow(name: "printer.press", value: "0.05", result: "0.05 mm", uses: "1", locked: true) { Link("From Prusa MK4", destination: "#") }
        ScopeHead(name: "Material", open: false, locked: true)
        ScopeHead(name: "Library parts", open: false)
      }
      HStack(spacing: 8) { PushButton("More ▾").id("E11"); Callout(11); PushButton("Paste set…").id("E12"); Callout(12); Spacer(); Callout(9); PushButton("Done", default: true).id("E9") }
    } }
    At(x: 600, y: 380) { Popup(width: 190) {
      HStack { Link("Width of Sketch 1", destination: "#"); Spacer(); Callout(10) }
      Link("Extrude 2 distance", destination: "#")
    }
    .id("E10") }
  }
} right: {
  Label("Properties")
  VBoxLayout { Text("Select something to see its settings").foregroundStyle(.secondary); Spacer() }.padding(6).frame(maxHeight: .infinity)
} history: {
  Step(label: "Sketch 1"); Step(label: "Extrude 1"); Step(label: "Shell 1"); Step(label: "Extrude 2"); Step(label: "Magnet holes")
  RollbackBar()
}
```

**States.**

- state empty: no project parameters → "No named values yet · Add your main sizes first, like width or wall" and + Add
- state error: a formula cannot be worked out → the row is red, with the reason in a line below it; the last good value stays in force
- state read-only: printer or material → grey field with a lock; the hover text names where to change it
- state shadowed: a part's value hides a project value of the same name → a line below the row says "Used in Back shell instead of the project's 10"
- state unfinished: the panel closes, or the project changes, while a row is typed → the text is kept and is there when the panel opens again; when the row itself is gone, a line below the list says "The row is gone. You were typing: wall * 2"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| + Add button | fixed label | opens an empty row in the selected group with the name field focused; its hover text is "Type a name, Enter, a value, Enter" |
| Parameter row | name, value field (SCR-PARAM-02), result in project units, and the number of features that use it | Enter in a new row goes from the name to the value, then accepts and opens the next empty row; Enter in another row accepts; Tab goes to the next field or row; only one row has fields at a time, and the field covers Value and Result |
| Yes/no row | a name and a Yes / No switch | created by typing yes or no as the value |
| Scope headings | Project first, then each part that has its own by its name, Printer, Material and Library parts; below the last two a heading per part | only scopes that have values; collapsible; read-only scopes show a lock |
| Group headings | named by the member, such as System and Bin | drag a row to another group, or a heading among the others; a group's menu has Rename, Move up, Move down, Copy set and Remove group |
| Where it lives link | on printer and material rows: "From Prusa MK4", "From Plywood, 3/4 in (birch)" | that of a stock closes the panel and opens the stock in the properties (SCR-WOOD-01); that of a printer is off, saying that it comes later |
| Search field | "Find a parameter" | filters by name; with no hit the list says: No name has "rale" in it |
| Variants tab | beside Values | opens SCR-PARAM-03; always enabled, its tooltip says what variants are; the panel is wider while it is open; Values and Variants always show their whole names: where the search field and + Add have no room beside them, those go in a row of their own below, rather than the tabs scrolling |
| Done button | fixed label | closes the panel |
| Uses list | after half a second on the count, or Show uses in the menu: "Width of Sketch 1, Extrude 2 distance" | a click goes to that use |
| More button | "More ▾" | the menu of I2 for the chosen rows |
| Paste set button | "Paste set…" | opens DLG-PARAM-03 with the set on the clipboard; when there is none, a red line below the list says "This isn't a set of parameters" |

</div>

**Entry and exit.**

- entry: Parameters on the toolbar, or command search
- right-click a row, the Menu key or Shift+F10: Rename (F2), Move up, Move down, Show uses ▸, Copy set (Ctrl/⌘+C), Paste set… (Ctrl/⌘+V), Move to ▸ project or a part, Put in group ▸, Add a group…, Remove group, Delete… (Del), Add the Gridfinity set…, Make template… (DLG-LIB-01); an entry that cannot be used is disabled and says why
- a change takes effect on Enter or when the field loses focus; one undo reverses it; Esc first closes the suggestions, then leaves the row as it was
- the panel lies over the upper left of the 3D view and never covers the view's own controls; Done, Esc, another tool or a sketch closes it
- several rows can be chosen for Copy set; a heading stands for the rows below it; Move up, Move down and Put in group take several rows too; the other entries need one row
- Put in group ▸ offers the groups, No group and New group…; New group… and Add a group… open a new heading with its name being typed; a group with nothing in it stands only in the list, until another project opens

### SCR-PARAM-02 Value field { #scr-param-02 }

**Kind:** — · **Use cases:** [UC-PARAM-01](#uc-param-01), [UC-PARAM-02](#uc-param-02) · **Status:** draft

**Purpose.**

The one control for numbers, used in every panel, label and table of the app.

Built so far (#22): the fields of the Parameters panel, the fields at the pointer in a sketch, the small dialog that changes a size, and the question for a new name. The extrude, the fillet and the other features have no dialog yet; they get this field with theirs. Until then only the drawing previews a value while it is typed, not the model.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/param"
@Screen(title: "Value field", id: "SCR-PARAM-02", device: .fit, chrome: "none")

HBoxLayout(alignment: .top, spacing: 28) {
  VStack(alignment: .leading, spacing: 10) {
    Text("While a name is typed").foregroundStyle(.secondary)
    Text("Fillet").bold()
    HStack(spacing: 8) { Label("Radius:").frame(width: 60); LineEdit("=r_").state(.focused).frame(width: 190).id("E1"); Callout(1) }
    HStack(alignment: .top, spacing: 8) {
      Label("").frame(width: 60)
      ListWidget {
        ListWidgetItem("r_corner   12 mm").selected()
        ListWidgetItem("r_grip   30 mm")
        ListWidgetItem("r_bend   3 mm")
      }
      .frame(width: 190).id("E2")
      Callout(2)
    }
  }
  .frame(width: 300)
  VStack(alignment: .leading, spacing: 10) {
    Text("While a formula is typed").foregroundStyle(.secondary)
    Text("Extrude").bold()
    HStack(spacing: 8) { Label("Distance:").frame(width: 60); LineEdit("height - 20").state(.focused).frame(width: 190) }
    HStack(spacing: 8) { Label("").frame(width: 60); Text("= 85 mm").bold().id("E3"); Callout(3) }
  }
  .frame(width: 300)
  VStack(alignment: .leading, spacing: 10) {
    Text("When the field is not being edited").foregroundStyle(.secondary)
    Text("Fillet").bold()
    HStack(spacing: 8) { Label("Radius:").frame(width: 60); PurpleField(text: "r_corner = 12 mm").id("E4"); Callout(4) }
    HStack(alignment: .top, spacing: 8) {
      Label("").frame(width: 60)
      Popup(width: 190) {
        HStack(spacing: 8) { Text("0.472 in").id("E5"); Callout(5) }
        Text("r_corner: Sketch 1, Fillet 2")
      }
    }
  }
  .frame(width: 300)
}
.padding(16)
```

**States.**

- state valid: → the result is shown; the drawing of a sketch previews it
- state new name: → Enter opens DLG-PARAM-01; leaving the field makes nothing: red border, "r_side is not a parameter yet. Press Enter to make it, or pick another name"
- state loop: → red border, "This goes round in a circle: a → b → a"
- state wrong kind: → red border, for example "This needs a length, but the formula gives an angle"
- state cannot read: → red border with the place marked, "I don't understand this after 'wall *'"
- state reference: the value is measured → grey in brackets, read-only

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Text | a number, a number with a unit, or a formula; a leading = is optional when a formula is typed | the typed text is kept and shown again when the field is opened |
| Suggestion list | matching parameters with their values, such as "wall 2 mm" | opens on = or the first letter; names that begin with the letters come first, then those that contain them; ↑ ↓ choose, Tab or Enter inserts; one that only contains the letters has to be chosen with ↓ first; the list moves with the field and never covers it |
| Result | the worked-out value after a formula, such as "= 85 mm" | updates while typing |
| Purple value | name = value for a single parameter; the formula with its value otherwise | shown when the field is not being edited; half a second of hovering shows the parameter's other uses, and a click on one goes there; a double-click changes the parameter |
| Other unit | the value in the other unit system | on hover |

</div>

**Entry and exit.**

- Enter accepts; Esc closes the list, then restores the former text; Tab accepts and moves to the next field; a refused text stays, and its reason shows on Enter or on leaving
- right-click, the Menu key or Shift+F10: Make parameter…, Change r_corner… (all its uses), Show uses ▸; an entry that cannot be used is disabled and says why; Use one parameter is on the sizes of a sketch (SCR-SKETCH-04.E7)

### SCR-PARAM-03 Variant table { #scr-param-03 }

**Kind:** — · **Use cases:** [UC-PARAM-04](#uc-param-04) · **Status:** draft

**Purpose.** The table that turns one model into a family of sizes.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/param"
@Screen(title: "bit-bins — HackCAD", id: "SCR-PARAM-03", device: .wide)

AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", units: "mm · 0.01 · printer: Prusa MK4", selected: "4 variants", hint: "Tick the parameters to vary") tools: {
  PrintTools(active: "Parameters")
} left: {
  Label("Model tree")
  TabWidget(selection: "Parts") {
    Tab("Parts") {
      TreeWidget {
        TreeWidgetItem("Baseplate") { ProcessChip(process: "print") }
        TreeWidgetItem("Bin") { ProcessChip(process: "print") }
      }
    }
    Tab("Sketches") { Label("") }
  }
  .frame(maxHeight: .infinity)
  Label("Library")
  ListWidget { ListWidgetItem("Hardware"); ListWidgetItem("Printer parts"); ListWidgetItem("Storage") }
} viewport: {
  ZStack(alignment: .topLeading) {
    Viewport(picture: "SCR-PARAM-03/viewport.svg", cube: "shared/cube-iso.svg")
    At(x: 12, y: 322) { FloatPanel(width: 880) {
      HStack(spacing: 8) {
        Text("Parameters").font(.headline)
        TabBar(items: ["Values", "Variants"], selection: "Variants")
      }
      HStack(spacing: 10) {
        Text("Columns to vary")
        HStack(spacing: 10) {
          CheckBox("grid"); CheckBox("unit_h"); CheckBox("units_x", checked: true); CheckBox("units_y", checked: true); CheckBox("units_h", checked: true)
          CheckBox("wall"); CheckBox("dividers", checked: true); CheckBox("magnets", checked: true); CheckBox("plate_x"); CheckBox("plate_y")
        }
        .id("E1")
        Callout(1)
      }
      VStack(alignment: .leading, spacing: 0) {
        HStack(spacing: 8) {
          Text("Name").bold().padding(.leading, 64).frame(width: 128, alignment: .leading)
          ForEach(["units_x", "units_y", "units_h", "dividers"]) { c in Text(c).bold().frame(width: 64, alignment: .leading) }
          Text("magnets").bold().frame(width: 70, alignment: .leading)
          Text("Quantity").bold().frame(width: 64, alignment: .leading)
          Text("Status").bold()
        }
        .padding(6)
        Divider()
        VariantRow(picture: "SCR-PARAM-03/screws.svg", name: "Screws", sizes: ["1", "1", "3", "0"], magnets: "Yes", quantity: "2") { Text("✓").bold().foregroundStyle(.green).id("E5"); Callout(5) }
        HStack(spacing: 0) { VariantRow(picture: "SCR-PARAM-03/bits.svg", name: "Bits", sizes: ["2", "1", "3", "1"], magnets: "Yes", quantity: "2") { Text("✓").bold().foregroundStyle(.green); Callout(2) } }.background(.blue.opacity(0.18)).id("E2")
        VariantRow(picture: "SCR-PARAM-03/drivers.svg", name: "Drivers", sizes: ["3", "1", "6", "0"], magnets: "Yes", quantity: "1") { Text("✓").bold().foregroundStyle(.green) }
        VariantRow(picture: "SCR-PARAM-03/tools.svg", name: "Tools", sizes: ["3", "2", "6", "2"], magnets: "Yes", quantity: "1", bad: true) { Text("⚠ Divider 2 runs into a magnet hole").foregroundStyle(.red) }
      }
      .frame(width: 856).background(.surface).border(.separator)
      HStack(spacing: 8) {
        PushButton("+ Add variant").id("E3"); Callout(3)
        PushButton("Show all", checked: true).id("E4"); Callout(4)
        Spacer()
        Link("Export ▸ Batch", destination: "#").id("E6"); Callout(6)
        PushButton("Done", default: true)
      }
    } }
  }
} right: {
  Label("Properties")
  VBoxLayout { Text("Select something to see its settings").foregroundStyle(.secondary); Spacer() }.padding(6).frame(maxHeight: .infinity)
} history: {
  Step(label: "Sketch 1"); Step(label: "Extrude 1"); Step(label: "Shell 1"); Step(label: "Extrude 2"); Step(label: "Magnet holes")
  RollbackBar()
}
```

**States.**

- state empty: no variants → "One model, many sizes · Tick what should vary, then add a row"
- state no parameters: → "Name some sizes first", with a link to the Values tab
- state drawing pictures: → a placeholder with a progress mark until the thumbnail is ready
- state failed row: → the row is red with the reason, such as "Divider 2 runs into a magnet hole"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Columns to vary | tick boxes over the project's parameters, in one line that scrolls sideways when they do not all fit | ticking adds a column filled with the present values |
| Variant row | thumbnail, name, one value field per column, quantity | a click on the thumbnail or the name brings the model to those sizes |
| + Add variant | fixed label | adds a row copied from the selected one |
| Show all | toggle | shows every variant side by side in the viewport, named |
| Status mark | green tick or red warning with a reason | per row, in a Status column after Quantity; the row the model has at present is highlighted |
| Export ▸ Batch link | fixed label | opens DLG-PARAM-04 |

</div>

**Entry and exit.**

- entry: Parameters ▸ Variants
- the model cuts to the chosen row's sizes; it does not animate
- Delete removes the selected row while no value is being typed; dragging a row by its number at the left reorders rows

### SCR-PARAM-04 Condition row { #scr-param-04 }

**Kind:** — · **Use cases:** [UC-PARAM-05](#uc-param-05) · **Status:** draft

**Purpose.** The row that makes a feature optional, and how an optional feature looks while it is off.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/param"
@Screen(title: "bit-bins — HackCAD", id: "SCR-PARAM-04", device: .wide)

AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", units: "mm · 0.01 · printer: Prusa MK4", selected: "Magnet holes", hint: "Every feature panel has a Condition row") tools: {
  PrintTools()
} left: {
  Label("Model tree")
  TabWidget(selection: "Parts") {
    Tab("Parts") {
      TreeWidget {
        TreeWidgetItem("Baseplate") { ProcessChip(process: "print") }
        TreeWidgetItem("Bin", expanded: true) {
          ProcessChip(process: "print")
          TreeWidgetItem("Body + shell")
          TreeWidgetItem("Dividers")
          TreeWidgetItem("Magnet holes").selected()
        }
      }
    }
    Tab("Sketches") { Label("") }
  }
  .frame(maxHeight: .infinity)
  Label("Library")
  ListWidget { ListWidgetItem("Hardware"); ListWidgetItem("Printer parts"); ListWidgetItem("Storage") }
} viewport: {
  ZStack(alignment: .topLeading) {
    Image("SCR-PARAM-04/viewport.svg").resizable().frame(width: 904, height: 682)
    At(x: 160, y: 520) { Popup(width: 170) {
      Text("Edit"); Text("Rename"); Text("Suppress")
      HStack(spacing: 8) { Text("Only when").bold().id("E4"); Callout(4) }
      Text("Roll back to here"); Text("Delete")
    } }
    At(x: 344, y: 640) { Popup(width: 220) { Text("Off: only when magnets = yes") } }
  }
} right: {
  Label("Properties")
  VBoxLayout(alignment: .leading, spacing: 10) {
    Text("Magnet holes").bold()
    FormLayout {
      FormRow("Insert as:") { ComboBox(items: ["Footprint"], currentText: "Footprint") }
      FormRow("Fit:") { ComboBox(items: ["Press"], currentText: "Press") }
      FormRow("Pattern:") { ComboBox(items: ["4 per foot"], currentText: "4 per foot") }
    }
    Separator()
    HStack(spacing: 8) { Text("Off at the moment").foregroundStyle(.secondary) }
    VStack(alignment: .leading, spacing: 0) {
      HStack(spacing: 8) { HStack(spacing: 8) { Label("Only when:"); ComboBox(items: ["Always", "magnets = yes", "magnets = no"], currentText: "magnets = yes").state(.focused).frame(width: 150) }.id("E1"); Callout(1) }
      HStack(alignment: .bottom, spacing: 8) {
        Text("").frame(width: 63)
        VStack(alignment: .leading, spacing: 8) {
          Text("Always"); Text("✓ magnets = yes").bold(); Text("magnets = no"); Divider(); Text("New yes/no parameter").id("E2")
        }
        .padding(6).frame(width: 150, alignment: .leading).background(.surface).border(.gray).shadow(radius: 4)
        Callout(2)
      }
    }
    Spacer()
    HBoxLayout(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("OK", default: true) }
  }
  .padding(6).frame(maxHeight: .infinity)
} history: {
  Step(label: "Sketch 1"); Step(label: "Extrude 1"); Step(label: "Shell 1"); Step(label: "Dividers")
  HStack(spacing: 5) { Image("SCR-PARAM-04/magnets.svg").frame(width: 22, height: 18); Text("Magnet holes").foregroundStyle(.gray) }.padding(.horizontal, 6).id("E3"); Callout(3)
  RollbackBar()
}
```

**States.**

- state always: no condition → the row reads "Always"
- state off now: the condition is not met → the panel shows "Off at the moment" above the row and the fields stay editable
- state parameter deleted: → DLG-PARAM-02 lists the condition as a use; replacing it by its value leaves the feature always on, or suppressed

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Condition row | below a line, "Only when:" with a dropdown: Always, then each yes/no parameter of the project or the part as "magnets = yes" and "magnets = no" | the last row of every feature's panel, before OK and Cancel |
| New yes/no parameter | the last entry of the dropdown, after a separator | opens DLG-PARAM-01 with Yes as the value; the new parameter is added to the project at once and picked |
| Greyed history step | the feature's name and picture in grey, not struck through, with a switch mark; the model tree row in grey | the hover text reads "Off: only when magnets = yes"; a dependent step reads "Not built, because Magnet holes is off" |
| Only when entry | on a step's right-click menu in the history | opens the panel with the row focused; disabled, with the reason as its tooltip, on a sketch and on a step that has no panel |

</div>

**Entry and exit.**

- changing the row previews the model at once

## UX requirements

### UXR-PARAM-001 Every number field is the same field { #uxr-param-001 }

Once a member has learned one field, they have learned them all.

| | Statement |
|---|---|
| C1 | Every field that takes a number, in every workspace, MUST accept units, formulas and parameter names as SCR-PARAM-02 describes. |
| C2 | A value that comes from a parameter MUST always be shown with its name and its number together. |
| C3 | Text typed in a field MUST be kept when it is refused, so that the member corrects it instead of typing it again. |
| V1 | The same formula, =wall * 2, is accepted in a sketch dimension, an extrude distance, a fillet radius and a pattern spacing. |

### UXR-PARAM-002 Values read in the project's units { #uxr-param-002 }

Woodworkers read fractions, machinists three decimals and printers millimetres. The numbers behind them are never rounded.

| | Statement |
|---|---|
| C1 | Results MUST be shown in project units: fractions of an inch to 1/32, inches to three decimals, or millimetres, as the project type sets. |
| C2 | A shown value that has been rounded SHOULD show its unrounded value on hover. |
| C3 | Units MUST be shown beside a result, and MUST NOT be required when typing. |
| V1 | In an inch project set to fractions, typing 3/4 shows 3/4 in, and hovering shows 19.05 mm. |
