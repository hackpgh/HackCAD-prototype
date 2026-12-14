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

1. While dragging, matching holes and faces on the target light up (SCR-ASM-01).
2. On release, the most likely joint is previewed; the member presses Enter to accept.
3. For a moving joint, the member picks the type in the Joint panel (DLG-ASM-01), then the moving part and what it moves on.
4. The member types the limits, such as 0 and travel, and drags the part to test it.

**Alternatives and exceptions.**

- **2a** the suggestion is wrong → Tab shows the next one; after the last, the part stays where it was dropped.
- **3a** the two picks cannot form this joint → the panel says what is missing, such as "A slider needs a straight edge or a flat face on each part".
- **4a** the new joint contradicts another → both joints are named, nothing moves, and Remove this joint and Change to are offered.
- **4b** the lower limit is above the upper one → the fields are marked and the old limits stay in use.

**Postconditions and record.** The joint is listed under Joints with its type and limits.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-ASM-02 Build and check a large assembly { #uc-asm-02 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-ASM-01](#scr-asm-01), [SCR-ASM-02](#scr-asm-02) | — |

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
| All personas | — | — | [SCR-ASM-01](#scr-asm-01), [SCR-ASM-04](#scr-asm-04) | — |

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
| All personas | — | — | [SCR-ASM-03](#scr-asm-03), [SCR-ASM-01](#scr-asm-01) | — |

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
  N3["Preview the most likely joint"]
  N4{"Enter, Tab or Escape?"}
  N5{"Footprint mode with missing holes?"}
  N6{"Another suggestion left?"}
  N7(["Part stays where it was dropped, not joined"]):::done
  N8["Cut the missing holes into the host"]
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

## Screens

### DLG-ASM-01 Joint { #dlg-asm-01 }

**Kind:** Panel · **Use cases:** [UC-ASM-01](#uc-asm-01) · **Status:** draft

**Purpose.** Says how one part may move against another, in everyday words.

**Mockup.** _To draw._

**States.**

- state picking: one part picked → "Now click what it moves on"
- state preview: both picked → the part sways through a tenth of its range once, or shows an arrow with reduced motion
- state contradiction: no solution → E6; the part stays where it was

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Type | - | Fixed, Slider, Revolute, Cylindrical, Planar and Ball, each with a small moving picture and one line, such as "Slider: moves along one line, like a drawer" |
| Moving part | pick | Filled in already when opened from Make it move |
| Moves on | pick | The part that stays still, with the axis or face that was found |
| Limits | number fields | Lowest and highest, in length or degrees; =travel is accepted, as are values of the part such as slide.travel; No limit for revolute |
| Same as first | several selected parts | Copies type and limits to the other selected parts |
| Contradiction card | solver | "This slider and Fixed: Carriage to Rail contradict each other", with Remove this joint and Change Fixed |

</div>

**Entry and exit.**

- entry: Joint (M), Make it move, or double-click a joint to edit it
- Enter or OK adds the joint; Escape removes the preview

### SCR-ASM-01 Assembly workspace { #scr-asm-01 }

**Kind:** Workspace · **Use cases:** [UC-ASM-01](#uc-asm-01), [UC-ASM-02](#uc-asm-02), [UC-ASM-03](#uc-asm-03), [UC-ASM-04](#uc-asm-04) · **Status:** draft

**Purpose.** Where parts are put together, joined, moved and checked.

**Mockup.** _To draw._

**States.**

- state empty: one part or none → "Drag parts here from the tree or the Library"
- state simplified: folded groups are drawn simply → the status block says "Simplified: Gantry"
- state missing source: an instance's source cannot be found → grey outline, red triangle and Find file

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Assembly toolbar | fixed | Insert, New sub-assembly, Joint, Position, Links, Motion, Explode, Interference, Print BOM |
| Assembly tree | instances | Parts and sub-assemblies with process chip and quantity; folded groups show "Gantry · 24 parts" |
| Joints list | joints and links | Type mark, the two part names and limits; "added automatically" on joints made for touching parts |
| Folded group | sub-assembly | Drawn as a simplified shape while another part is being edited |
| Joint suggestion | connectors | Ghost of the part in place with "Enter to accept · Tab for next (1 of 4)" |
| Process filter | chips | Row of chips above the tree; several can be on, and "Showing 12 of 31" appears beside them |
| Make it move | selected part in Model | Button in the part's menu and properties; opens this workspace with the Joint panel and the part already picked |
| Placement count | part constraints | In the status block: "6 placed · 2 free" |

</div>

**Entry and exit.**

- entry: the Assembly tab (Ctrl/Cmd+2), or Make it move in Model
- Dragging a part moves it only as its joints allow; a part held by a fixed joint moves the whole fixed group
- M opens the Joint panel; Escape leaves it
- Double-clicking a sub-assembly opens it in place, with the rest dimmed

### SCR-ASM-02 Explode and interference { #scr-asm-02 }

**Kind:** Panel · **Use cases:** [UC-ASM-02](#uc-asm-02) · **Status:** draft

**Purpose.** Answers two questions: in what order does it go together, and does anything hit?

**Mockup.** _To draw._

**States.**

- state not checked: → Check button with the number of bodies
- state clean: → "9 bodies checked. 0 overlaps." with a check mark
- state overlaps: → E4 with a red triangle
- state out of date: a part or joint moved → "Moved since this check"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Explode slider | joints | From Assembled to Exploded; parts leave along their joint directions, last-joined first |
| Build order | joints | Numbered list that follows the slider |
| Include reference parts | - | On by default, so that travel envelopes and cameras count |
| Overlaps | check result | Pairs with the size of the overlap; click to zoom to it, with the overlap drawn red and hatched |
| Intended fits | fits on features | Press fits and similar, listed apart |
| Tightest gap | check result | "0.2 mm · Front shell to Back shell" |
| Positions | joints | As shown, All open, or All closed |

</div>

**Entry and exit.**

- entry: Explode or Interference in the toolbar
- While Explode is open, Space switches between assembled and exploded; elsewhere Space repeats the last tool

### SCR-ASM-03 Bill of materials { #scr-asm-03 }

**Kind:** Preview · **Use cases:** [UC-ASM-04](#uc-asm-04) · **Status:** draft

**Purpose.** One page to take to the shop.

**Mockup.** _To draw._

**States.**

- state undecided: parts without a process → "Not decided" first, with chips to set it
- state empty: no parts to make or buy → "Reference parts are never listed. Add a part to make or buy."

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Groups | process chips | Print, Cut, Laser, CNC, Cast and Buy; empty groups are left out |
| Rows | parts and library data | Quantity, name, size or cut length, material and supplier part |
| Cut list | stock parts | Beside the Cut group, with lengths in project units |
| Cables and belts | electronics and motion | Lengths to buy, including the spare |
| Print, PDF, CSV | - | Letter or A4 |

</div>

**Entry and exit.**

- entry: Print BOM in the toolbar

### SCR-ASM-04 Position panel { #scr-asm-04 }

**Kind:** Panel · **Use cases:** [UC-ASM-03](#uc-asm-03) · **Status:** draft

**Purpose.** Positions whole parts with the words members know from sketches.

**Mockup.** _To draw._

**States.**

- state nothing selected: → "Select a part to position"
- state lost reference: the opening no longer exists → the constraint turns red with Pick again; the part stays where it was

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Constraint buttons | selection | Centre on, Concentric, Distance, Align, Equal spacing, Symmetric, Angle and Lock position; those that do not fit the selection are hidden, and Show all reveals them with what to select |
| Value | constraint | Number field that accepts parameters, for Distance, Equal spacing and Angle |
| Constraint list | part | In words: "Display is centred on Screen window", each with Edit, Turn off and Delete |
| State | solver | "Placed", "Partly placed: can slide left and right" or "Free" |
| Conflict card | solver | The same card as in sketches, naming the constraints involved |

</div>

**Entry and exit.**

- entry: Position in the toolbar, or a part's right-click menu

## UX requirements

### UXR-ASM-001 Placed, partly placed and free look different without colour { #uxr-asm-001 }

The colours follow the UX design: solid ink, blue arrows, and blue dashes.

| | Statement |
|---|---|
| C1 | Placed parts MUST be drawn solid; partly placed parts MUST show an arrow for each direction still free; free parts MUST have a dashed outline and a "free" tag. |
| C2 | The three states MUST be distinguishable in a black-and-white screenshot. |
| V1 | Convert a screenshot with all three states to grayscale and name the state of each part. |
