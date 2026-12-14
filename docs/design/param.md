# Parameters panel, variants

## Use cases

### UC-PARAM-01 Change one value and let the model follow { #uc-param-01 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-PARAM-01](#scr-param-01), [SCR-PARAM-02](#scr-param-02), [DLG-PARAM-02](#dlg-param-02) | — |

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
- **3a** a printer or material value is clicked → it is read-only, with a link to the profile or stock where it can be changed.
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
| All personas | — | — | [SCR-PARAM-01](#scr-param-01), [DLG-PARAM-03](#dlg-param-03) | — |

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

- **2a** the clipboard holds no set → Paste set is grey.

**Postconditions and record.** The second project has its own copies. Changing one project does not change the other.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-PARAM-04 Build and export a family of sizes { #uc-param-04 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-PARAM-03](#scr-param-03), [DLG-PARAM-04](#dlg-param-04) | — |

**Serves.** [F-PRM-3](../definition/features/prm.md#f-prm-3-design-tables-variants-and-configurator) · **Satisfies.** F-PRM-3.AC1, F-PRM-3.AC2, F-PRM-3.AC3, F-PRM-3.AC4

**Goal.** Define the sizes needed, check them and export them all.

**Preconditions.**

1. The part's main sizes are parameters.

**Trigger.** The member clicks Parameters ▸ Variants.

**Main success scenario.**

1. Tick the parameters that vary; each becomes a column (SCR-PARAM-03).
2. Add a row per variant: a name, its values and a quantity. A thumbnail appears in each row.
3. Click a row. The model animates to those sizes.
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
| All personas | — | — | [SCR-PARAM-04](#scr-param-04), [SCR-PARAM-01](#scr-param-01) | — |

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

## Screens

### DLG-PARAM-01 New parameter { #dlg-param-01 }

**Kind:** — · **Use cases:** [UC-PARAM-02](#uc-param-02) · **Status:** draft

**Purpose.** The small question that turns an unknown name into a parameter without leaving the field.

**Mockup.** _To draw._

**States.**

- state name taken: → "wall exists already (2 mm)", with Use it and Pick another name
- state name not allowed: → "Names start with a letter and use letters, numbers and _", with a suggestion
- state several new names: the formula has more than one → one row per name

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Question | "r_side is new. Value?" | directly under the value field |
| Value field | pre-filled with the size the field had before | accepts a number, a unit or a formula |
| Name field | shown for Make parameter: the suggested name, such as corner_radius from "Corner radius" | editable |
| Create and Cancel | fixed labels | Create is the default; Cancel returns to the field |

</div>

**Entry and exit.**

- Enter creates and accepts the field; Esc returns to the field unchanged

### DLG-PARAM-02 Delete a parameter in use { #dlg-param-02 }

**Kind:** — · **Use cases:** [UC-PARAM-01](#uc-param-01) · **Status:** draft

**Purpose.** The question before a parameter in use is deleted. The first choice never changes the model.

**Mockup.** _To draw._

**States.**

- state not in use: → the dialog does not open; the parameter is deleted at once
- state no other parameter: → E3 is disabled with "No other length to use"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Question | "wall is used in 10 places. What should replace it?" | names the parameter and the count |
| Its value now | "2 mm, as a plain number" | the first choice and the default |
| Another parameter | a list of parameters of the same kind | enabled when one is picked |
| Places list | each use | collapsed; a click highlights the use |
| Replace and delete, Cancel | fixed labels | the first deletes the parameter and puts the choice in its place |

</div>

**Entry and exit.**

- entry: Delete on a row that is in use
- one undo restores the parameter and every use

### DLG-PARAM-03 Paste a parameter set { #dlg-param-03 }

**Kind:** — · **Use cases:** [UC-PARAM-03](#uc-param-03) · **Status:** draft

**Purpose.** The preview of a pasted set, where clashes of names are settled before anything is added.

**Mockup.** _To draw._

**States.**

- state missing name: a formula uses a name that is in neither project → the row says "Needs wall; it will be added as the number 1.2"
- state same already: every name and value exists → "You already have all of these"; Add is disabled

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Heading | "Add 2 parameters from Gridfinity" | the set's name and count |
| Rows | each name with its value | in the order of the set |
| Choice on a clash | Keep mine · Use theirs · Add as a new name | shown on a name that already exists with another value; Keep mine is selected |
| Group | the group the parameters go into | pre-filled with the set's name |
| Add and Cancel | fixed labels | Add brings in the whole set at once |

</div>

**Entry and exit.**

- entry: Paste set, or Copy set ▸ To another project

### DLG-PARAM-04 Batch export { #dlg-param-04 }

**Kind:** — · **Use cases:** [UC-PARAM-04](#uc-param-04) · **Status:** draft

**Purpose.** Batch export belongs to variants, so its window is described here; single-part export is in the EXPORT area.

**Mockup.** _To draw._

**States.**

- state unknown name: → "There is no parameter called units_w" under the field; Export is disabled
- state same name twice: → both rows are red with "Screws and Bits would overwrite each other"; Export is disabled
- state files exist: → "2 of these files exist already", with Replace and Cancel
- state working: → a progress bar with the variant's name, and Cancel
- state finished: → "5 files written", with Show in folder; failed variants are listed with their reason

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Format | 3MF or STL | remembers the last choice |
| Parameter buttons | one per varied parameter, such as {units_x} | above the name field; a click inserts the name at the cursor |
| Name field | a pattern such as bin-{units_x}x{units_y}x{units_h} | the extension is added by the format |
| Include rows | one tick per other part, such as "Include baseplate", each with its own name field | off by default |
| File list | the name each variant will get | updates while typing |
| Folder | the last used folder | Browse opens the system dialog |
| Export button | "Export 5 files" | counts the files |

</div>

**Entry and exit.**

- entry: Export ▸ Batch, or the link in SCR-PARAM-03
- Cancel while working keeps the files already written and says which they are

### SCR-PARAM-01 Parameters panel { #scr-param-01 }

**Kind:** — · **Use cases:** [UC-PARAM-01](#uc-param-01), [UC-PARAM-03](#uc-param-03), [UC-PARAM-05](#uc-param-05) · **Status:** draft

**Purpose.** The table of every named value the project can use, with the ones it owns at the top.

**Mockup.** _To draw._

**States.**

- state empty: no project parameters → "No named values yet · Add your main sizes first, like width or wall" and + Add
- state error: a formula cannot be worked out → the row is red with the reason; the last good value stays in force
- state read-only: printer or material → grey field with a lock; the hover text names where to change it
- state shadowed: a part's value hides a project value of the same name → the row says "Used in Back shell instead of the project's 10"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| + Add button | fixed label | opens an empty row in the selected group with the name field focused |
| Parameter row | name, value field (SCR-PARAM-02), result in project units, and the number of features that use it | Enter accepts and opens the next row; Tab moves between fields |
| Yes/no row | a name and a Yes / No switch | created by typing yes or no as the value |
| Scope headings | Project first, then Part (one heading per part that has its own), Printer, Material and Library parts | collapsible; read-only scopes show a lock |
| Group headings | named by the member, such as System and Bin | drag a row to another group; a group's menu has Rename, Copy set and Remove group |
| Where it lives link | on printer and material rows: "From Prusa MK4" | opens the printer profile or the stock |
| Search field | "Find a parameter" | filters by name |
| Variants tab | beside Values | opens SCR-PARAM-03 |
| Done button | fixed label | closes the panel |
| Uses list | on hover or on the count: "Width of Sketch 1, Extrude 2 distance" | a click goes to that use |

</div>

**Entry and exit.**

- entry: Parameters on the toolbar, or command search
- right-click a row: Rename, Move to part or project, Copy, Delete
- a change takes effect on Enter or when the field loses focus; one undo reverses it

### SCR-PARAM-02 Value field { #scr-param-02 }

**Kind:** — · **Use cases:** [UC-PARAM-01](#uc-param-01), [UC-PARAM-02](#uc-param-02) · **Status:** draft

**Purpose.** The one control for numbers, used in every panel, label and table of the app.

**Mockup.** _To draw._

**States.**

- state valid: → the result is shown and the model previews it
- state new name: → DLG-PARAM-01
- state loop: → red border, "This goes round in a circle: a → b → a"
- state wrong kind: → red border, for example "This needs a length, but the formula gives an angle"
- state cannot read: → red border with the place marked, "I don't understand this after 'wall *'"
- state reference: the value is measured → grey in brackets, read-only

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Text | a number, a number with a unit, or a formula; a leading = is optional when a formula is typed | the typed text is kept and shown again when the field is opened |
| Suggestion list | matching parameters with their values, such as "wall 2 mm" | opens on = or the first letter; ↑ ↓ choose, Tab or Enter inserts |
| Result | the worked-out value after a formula, such as "= 85 mm" | updates while typing |
| Purple value | name = value for a single parameter; the formula with its value otherwise | shown when the field is not being edited; hover shows the parameter's other uses |
| Other unit | the value in the other unit system | on hover |

</div>

**Entry and exit.**

- Enter accepts; Esc restores the former text; Tab accepts and moves to the next field
- right-click: Make parameter, Use one parameter, Show uses

### SCR-PARAM-03 Variant table { #scr-param-03 }

**Kind:** — · **Use cases:** [UC-PARAM-04](#uc-param-04) · **Status:** draft

**Purpose.** The table that turns one model into a family of sizes.

**Mockup.** _To draw._

**States.**

- state empty: no variants → "One model, many sizes · Tick what should vary, then add a row"
- state no parameters: → "Name some sizes first", with a link to the Values tab
- state drawing pictures: → a placeholder with a progress mark until the thumbnail is ready
- state failed row: → the row is red with the reason, such as "Divider 2 runs into a magnet hole"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Columns to vary | tick boxes over the project's parameters | ticking adds a column filled with the present values |
| Variant row | thumbnail, name, one value field per column, quantity | a click on the thumbnail or the name brings the model to those sizes |
| + Add variant | fixed label | adds a row copied from the selected one |
| Show all | toggle | shows every variant side by side in the viewport, named |
| Status mark | green tick or red warning with a reason | per row |
| Export ▸ Batch link | fixed label | opens DLG-PARAM-04 |

</div>

**Entry and exit.**

- entry: Parameters ▸ Variants
- the model animates to the chosen row; with reduce motion it cuts
- Delete removes the selected row; drag reorders rows

### SCR-PARAM-04 Condition row { #scr-param-04 }

**Kind:** — · **Use cases:** [UC-PARAM-05](#uc-param-05) · **Status:** draft

**Purpose.** The row that makes a feature optional, and how an optional feature looks while it is off.

**Mockup.** _To draw._

**States.**

- state always: no condition → the row reads "Always"
- state off now: the condition is not met → the panel shows "Off at the moment" beside the row and the fields stay editable
- state parameter deleted: → DLG-PARAM-02 lists the condition as a use; replacing it by its value leaves the feature always on, or suppressed

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Condition row | "Only when" with a dropdown: Always, then each yes/no parameter as "magnets = yes" and "magnets = no" | the last row of every feature's panel |
| New yes/no parameter | the last entry of the dropdown | opens DLG-PARAM-01 with Yes as the value |
| Greyed history step | the feature's name and picture in grey | the hover text reads "Off: only when magnets = yes" |
| Only when entry | on a feature's right-click menu | opens the panel with the row focused |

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
