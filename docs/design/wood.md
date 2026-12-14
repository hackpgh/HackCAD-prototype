# Woodworking tools and plans

## Use cases

### UC-WOOD-01 From stock to a tested bookshelf { #uc-wood-01 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| — | — | — | [SCR-WOOD-01](#scr-wood-01), [SCR-WOOD-02](#scr-wood-02), [SCR-WOOD-03](#scr-wood-03), [SCR-WOOD-04](#scr-wood-04) | [FL-WOOD-01](#fl-wood-01) |

**Serves.** [F-WOOD-1](../definition/features/wood.md#f-wood-1-stock-library), [F-WOOD-2](../definition/features/wood.md#f-wood-2-cut-parts-from-stock-with-grain), [F-WOOD-3](../definition/features/wood.md#f-wood-3-joinery), [F-WOOD-8](../definition/features/wood.md#f-wood-8-test-fit-and-exploded-build-order) · **Satisfies.** F-WOOD-1.AC1, F-WOOD-1.AC2, F-WOOD-1.AC3, F-WOOD-1.AC5, F-WOOD-2.AC1, F-WOOD-2.AC2, F-WOOD-2.AC4, F-WOOD-3.AC1, F-WOOD-3.AC3, F-WOOD-3.AC4, F-WOOD-3.AC5, F-WOOD-8.AC1, F-WOOD-8.AC2, F-WOOD-8.AC3, F-WOOD-8.AC4

**Goal.** Build from real stock, with joints that fit (SRC-15#p9 UC-11, first half).

**Preconditions.**

1. A Woodworking project is open.

**Trigger.** The member opens the Sheet goods shelf.

**Main success scenario.**

1. On SCR-WOOD-01 the member clicks Use this stock on 3/4 in plywood.
2. On SCR-WOOD-02 the member cuts two sides and a shelf, typing sizes and choosing the grain.
3. The member places the shelf between the sides, selects a side and the shelf, and opens SCR-WOOD-03.
4. The member chooses Dado; both parts change in the preview; the member presses Enter.
5. Test fit runs; SCR-WOOD-04 reads "All joints fit".
6. The member plays the build order in the exploded view.

**Alternatives and exceptions.**

- **2a** the part is larger than the sheet → red outline with the sheet's size; the part is not made
- **4a** the two parts do not meet → the type is grey with the reason
- **5a** a gap or overlap is found → amber outline with its size; Fix fit closes it, or the member edits the part

**Postconditions and record.** Parts with stock, grain and joints, and a build order, ready for the cut list.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-WOOD-02 Cabinet with drawers, and a wide top { #uc-wood-02 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| — | — | — | [DLG-WOOD-01](#dlg-wood-01), [SCR-WOOD-05](#scr-wood-05) | — |

**Serves.** [F-WOOD-4](../definition/features/wood.md#f-wood-4-cabinet-drawers-glue-up-mill-to) · **Satisfies.** F-WOOD-4.AC1, F-WOOD-4.AC2, F-WOOD-4.AC3, F-WOOD-4.AC4, F-WOOD-4.AC5

**Goal.** Get all panels of a cabinet, its drawers or a glued top from a few sizes.

**Preconditions.**

1. The project has a sheet stock, and a lumber stock for the top.

**Trigger.** The member clicks Cabinet.

**Main success scenario.**

1. In DLG-WOOD-01 the member types width, depth and height, and clicks OK.
2. The member hovers the panel list and sees each panel light up.
3. The member clicks the front opening, then Drawers; sets 3, Graduated and the slides.
4. The member clicks Panel from boards; in SCR-WOOD-05 sets 44 × 22 and boards about 5 1/2 in.

**Alternatives and exceptions.**

- **1a** a panel must differ → Edit panel changes only that one
- **3a** the slides are too long → the next shorter one is offered

**Postconditions and record.** Panels, boxes, fronts and boards, each a part with its stock, follow the sizes given.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-WOOD-03 Design a turned leg and print its template { #uc-wood-03 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| — | — | — | [SCR-WOOD-06](#scr-wood-06), [DLG-WOOD-02](#dlg-wood-02) | — |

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
| — | — | — | [SCR-WOOD-07](#scr-wood-07) | — |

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
| — | — | — | [SCR-WOOD-01](#scr-wood-01), [SCR-WOOD-08](#scr-wood-08), [DLG-WOOD-03](#dlg-wood-03) | — |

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
| — | — | — | [SCR-WOOD-09](#scr-wood-09) | — |

**Serves.** [F-FAB-1](../definition/features/fab.md#f-fab-1-fabrication-process-per-part) · **Satisfies.** F-FAB-1.AC1, F-FAB-1.AC2, F-FAB-1.AC3, F-FAB-1.AC4

**Goal.** Send each part to the machine that makes it.

**Preconditions.**

1. The project has bodies made in different ways.

**Trigger.** The member clicks the chip of a body.

**Main success scenario.**

1. On SCR-WOOD-09 the member chooses laser for the acrylic face.
2. The member filters the tree by print to check nothing is missing.
3. The member clicks Export ▸ By process and reads the groups.
4. The member clicks Export all.

**Alternatives and exceptions.**

- **3a** a body is in the wrong group → clicking it selects it, and its chip can be changed there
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

## Screens

### DLG-WOOD-01 Cabinet and Drawers { #dlg-wood-01 }

**Kind:** — · **Use cases:** [UC-WOOD-02](#uc-wood-02) · **Status:** draft

**Purpose.** Three numbers in, five panels out, and a list that shows what was made (UF-02).

**Mockup.** _To draw._

**States.**

- state no sheet stock: → "Pick a sheet stock first" with a button to the shelf
- state too small: the inside would be 0 or less → red field with the smallest possible size
- state slides too long: → "22 in slides need 22 1/2 in inside; this cabinet has 20" and the next shorter slide is offered

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Outside size | — | "Width", "Depth", "Height"; any field takes a formula |
| Joinery and Back | — | "Dado and rabbet"; "1/4 in, in a groove" |
| Panel list | after OK | "Top", "Bottom", "Left side", "Right side", "Back", each with "Edit joint" and "Edit panel" |
| Drawers: Count and Heights | — | a number; "Even" or "Graduated (smallest on top)" as pictures |
| Drawers: Slides | Hardware shelf | "Side mount, 22 in, 1/2 in gap" |
| Drawers: Boxes and Fronts | — | "1/2 in plywood, rabbet joints"; "Overlay 3/8 in" or "Inset" as pictures |
| Section picture | the opening | drawn in section with each gap labelled, while a choice is hovered |

</div>

**Entry and exit.**

- entry: "Cabinet" in the toolbar; click a front opening ▸ "Drawers"
- hover a row of E3 → that panel is highlighted in the view
- Edit panel → opens that panel's sizes; the cabinet keeps its other panels

### DLG-WOOD-02 Turning template { #dlg-wood-02 }

**Kind:** — · **Use cases:** [UC-WOOD-03](#uc-wood-03) · **Status:** draft

**Purpose.** The reminder comes before the print window, the only place where scaling can go wrong.

**Mockup.** _To draw._

**States.**

- state reminder: after Print → "In the print window choose Actual size, not Fit to page. Then measure the 1 in square." with "Continue"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Scale | — | fixed at "1:1" |
| Paper | — | "Letter, tiled", "Tabloid, tiled"; the line "2 pages" |
| Station table | the profile | distance from the top and diameter of each station |
| Page preview | — | pages with overlap marks and the check square |
| Print and Save PDF | — | buttons |

</div>

**Entry and exit.**

- entry: select the turned part ▸ "Drawing" ▸ "Turning template"
- Continue → opens the system's print window

### DLG-WOOD-03 Plan set { #dlg-wood-03 }

**Kind:** — · **Use cases:** [UC-WOOD-05](#uc-wood-05) · **Status:** draft

**Purpose.** One click makes the paper for the shop; ticks take away what is not needed.

**Mockup.** _To draw._

**States.**

- state nothing to plan: → "Make a part first"
- state places to look at: Test fit found something → amber "2 places don't fit · Look first", and export is still allowed

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Sheets | — | tick list: "Overall", "Exploded", one per part, "Joinery details", "Cut list", "Sheet layout"; ticked ones are made |
| Paper | — | "Letter" or "Tabloid" |
| 1:1 templates | curved parts | tick per part, "adds 2 pages" |
| Preview | — | thumbnails in order |
| Export PDF | — | default button |

</div>

**Entry and exit.**

- entry: Drawing tab ▸ "Plan set", or "Print plans" in the toolbar
- drag a thumbnail → changes the order
- the last choices are kept for the project

### SCR-WOOD-01 Lumber and sheet shelves, and the Stock list { #scr-wood-01 }

**Kind:** — · **Use cases:** [UC-WOOD-01](#uc-wood-01), [UC-WOOD-05](#uc-wood-05) · **Status:** draft

**Purpose.** Nominal names for finding, true sizes for modelling, always side by side.

**Mockup.** _To draw._

**States.**

- state empty list: → "No stock yet · Pick a board or sheet and click Use this stock"
- state edited: an actual size differs from the library → "edited · library says 23/32 in" beside it
- state error: a size is 0 or milled size is larger than rough → red field, "A board can't be milled thicker than it is"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Stock cards | shelves "Lumber" and "Sheet goods" | name, true size underneath ("Plywood, 3/4 in (birch)" over "actual 0.71 in · 48 × 96"), picture |
| Use this stock | on every card | makes it the stock of the selected part, or of the parts drawn next |
| Set as project stock | card menu and panel | new wood bodies start with it |
| Mill to | panel of rough lumber | "Thickness" with "3/4", or "Square" with a size or parameter |
| Stock list | the project's stocks | rough and milled size, number of parts, "project stock" mark |
| Edit sizes | panel | fields for actual thickness, width and length, with "Reset to library" |

</div>

**Entry and exit.**

- double-click a card → same as E2
- drag a card into the view → places a sheet or board at the origin
- hover an actual size → the line "Sold as 3/4 in, really 23/32 in"

### SCR-WOOD-02 Cut from stock { #scr-wood-02 }

**Kind:** — · **Use cases:** [UC-WOOD-01](#uc-wood-01) · **Status:** draft

**Purpose.** Cutting a part should feel like marking out a sheet: two sizes and which way the grain runs.

**Mockup.** _To draw._

**States.**

- state no stock: → the tool asks in the hint bar, "Pick a stock first", and opens the shelf
- state too big: the rectangle leaves the stock → red outline and "Longer than the sheet (96 in)"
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
- drag on the sheet from a corner → the rectangle; on a board, drag along it
- Enter or OK → the part is made, with a cut chip; Esc → nothing is made

### SCR-WOOD-03 Joinery { #scr-wood-03 }

**Kind:** — · **Use cases:** [UC-WOOD-01](#uc-wood-01) · **Status:** draft

**Purpose.** One tool for six joints. Both parts change in the preview, because that is the thing to understand.

**Mockup.** _To draw._

**States.**

- state needs parts: fewer than two parts selected → "Pick two parts that meet"
- state cannot join: the parts do not meet, or the type does not suit them → the type is grey with the reason, "A box joint needs two parts that meet at a corner"
- state gap or overlap after the joint → amber outline with its size and "Fix fit"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Joint type | — | picture list: "Dado", "Rabbet", "Mortise and tenon", "Dowel", "Pocket hole", "Box joint" |
| Parts | the selection | "Side gets the groove · Shelf goes in", with "Swap" |
| Sizes | defaults from the parts' thickness | the fields of the chosen type, such as "Tenon thickness 1/4", "Length 1", "Shoulders all round" |
| Apply to all | similar pairs found | "Apply to all 4 aprons" |
| Result line | after OK | "8 joints · 4 parts got longer", and the parts are highlighted |

</div>

**Entry and exit.**

- entry: select two or more parts ▸ "Joinery"
- choose a type → the ghost of both parts changes at once
- "Swap" → the groove moves to the other part
- Enter commits both parts in one step; one Undo removes the joint
- Fix fit → the part in the joint is resized to close the gap

### SCR-WOOD-04 Test fit and build order { #scr-wood-04 }

**Kind:** — · **Use cases:** [UC-WOOD-01](#uc-wood-01) · **Status:** draft

**Purpose.** Report on one side, rehearsal on the other: both answer "will it go together?"

**Mockup.** _To draw._

**States.**

- state nothing to check: no joints → "Join two parts to test the fit"
- state found: → each place is outlined in amber (gap) or red and hatched (overlap) in the view
- state playing: the part of the current step moves in along its joint; the list marks the step

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Result line | last check | "All joints fit" with a green check mark, or "2 places to look at" |
| Places list | gaps and overlaps | "Gap 1/16 in · Shelf 2 in Left side", with "Fix fit" and "Show" |
| Build order | steps | numbered list of parts; drag to reorder |
| Explode slider | — | from together to apart; "Play" steps through the order |
| Print order | — | adds the exploded sheet to the plans |

</div>

**Entry and exit.**

- entry: "Test fit" in the toolbar; it also runs after every joint
- click a place → the view zooms to it
- Space → plays or pauses; left and right arrows step

### SCR-WOOD-05 Panel from boards { #scr-wood-05 }

**Kind:** — · **Use cases:** [UC-WOOD-02](#uc-wood-02) · **Status:** draft

**Purpose.** Shows the one thing beginners do not know about wide tops, at the moment they make one.

**Mockup.** _To draw._

**States.**

- state one board: the panel is no wider than a board → "One board is wide enough"
- state no lumber stock: → "Pick a lumber stock first"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Size and stock | — | "Length", "Width", the lumber stock |
| Board width | — | "about 5 1/2 in"; the line under it says "4 boards, 5 1/2 in each" |
| End-grain picture | the boards | board ends with rings curving up and down in turn, and the line "Alternating rings keep the top flatter" |

</div>

**Entry and exit.**

- entry: "Panel from boards" in the toolbar
- drag a joint between two boards → changes their widths

### SCR-WOOD-06 Turning profile { #scr-wood-06 }

**Kind:** — · **Use cases:** [UC-WOOD-03](#uc-wood-03) · **Status:** draft

**Purpose.** A sketch with a lathe's habits: an axis, diameters and stations.

**Mockup.** _To draw._

**States.**

- state open outline: → "Close the outline at the centre line" with the gap marked
- state too thick: a diameter is larger than the blank → red dimension and "The blank is 2 1/4 in"
- state crosses the axis: → the crossing part is red, "Stay on one side of the centre line"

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

- entry: click a face of the blank ▸ "Sketch" ▸ "Turning profile"
- D, then a point of the outline → a diameter and its station
- Revolve leg → commits and returns to 3D

### SCR-WOOD-07 Inlay { #scr-wood-07 }

**Kind:** — · **Use cases:** [UC-WOOD-04](#uc-wood-04) · **Status:** draft

**Purpose.** Plain words for the fit, and a picture for the radius (UF-52).

**Mockup.** _To draw._

**States.**

- state open shape: → "The shape is not closed" with the gap marked
- state too fine: a part of the shape is narrower than the smallest bit → marked amber, "A 1/8 in bit can't reach here"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Pocket depth | — | "1/8 in" |
| Insert stock | stocks at least as thick as the pocket | "Maple 1/8 in" |
| Fit | — | "Tight (glue-in)", "Standard", "Loose" with the number per side beside it |
| Minimum inside radius | the shape and the bits | "1/16 in"; hover shows the bit and the corner it makes |
| Preview | — | pocket and insert, corners that changed marked |

</div>

**Entry and exit.**

- entry: select a closed shape on a face ▸ "Inlay"
- OK → makes both parts in one step

### SCR-WOOD-08 Cut list, Lumber order and Sheet layout { #scr-wood-08 }

**Kind:** — · **Use cases:** [UC-WOOD-05](#uc-wood-05) · **Status:** draft

**Purpose.** Three views of the same parts: what to cut, what to buy, where to cut it.

**Mockup.** _To draw._

**States.**

- state empty: no cut parts → "No parts to cut yet · Cut a part from stock"
- state does not fit: a part is larger than its sheet → listed above the layout in red with its size
- state no stock: a body is marked cut but has no stock → amber row "Pick a stock"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Cut list | parts with the cut process | grouped by stock; "Part", "Qty", "Thickness", "Width", "Length", "Grain", "Notes" |
| Notes | joints | "+1 in tenon, 2 ends" |
| Rough sizes | — | switch; shows each part with the extra for milling |
| Lumber order | — | per stock: board feet, sheets or pieces; "Waste" with "FAS · 20 %" or "#1 common · 30 %", or a number |
| Sheet layout | sheets | each sheet with labelled parts, grain lines, "81 % used" |
| Kerf and Grain | saw profile | "1/8 in"; "Keep grain direction" on; each with a one-line explanation on hover |
| Optimise | — | recomputes the layout |
| Save CSV, Print | — | buttons |

</div>

**Entry and exit.**

- entry: "Cut list" in the toolbar, then the tabs "Cut list", "Lumber order", "Sheet layout"
- click a row → selects the part in the view, and the reverse
- change a size in the model → the lists change at once

### SCR-WOOD-09 Process chips { #scr-wood-09 }

**Kind:** — · **Use cases:** [UC-WOOD-06](#uc-wood-06) · **Status:** draft

**Purpose.** Chips live in the model tree of every project type. They are designed here because the woodworking stage is where they first matter.

**Mockup.** _To draw._

**States.**

- state ref: → the body is drawn grey and see-through with a lock icon
- state filtered: → the tree shows a line "Showing print only · Show all"
- state nothing to write: a group has no file format yet or no parts ready → its row is grey with the reason

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Chip | every body in the model tree | icon and word: "print" blue, "cut" amber, "laser" red, "CNC" orange, "cast" slate, "bought" pink, "ref" grey |
| Chip menu | — | the seven processes, each with one line: "Reference only: checked, never made" |
| Process filter | top of the model tree | "All" and the processes in use |
| By process | export window | one row per process with its bodies and its files: "Cut · 12 parts · cut list, plans", "Laser · 1 part · DXF" |

</div>

**Entry and exit.**

- click a chip → the menu; choosing a process is one undoable step
- several bodies selected → the change applies to all of them
- Export ▸ "By process" ▸ "Export all" → writes a folder per process

## UX requirements

### UXR-WOOD-001 Shop words, true sizes { #uxr-wood-001 }

Members speak in nominal sizes and cut in true ones. The screen must always show which is which.

| | Statement |
|---|---|
| C1 | Lengths in woodworking projects MUST be shown as fractions to the nearest 1/32 in, with the exact decimal on hover. |
| C2 | Every stock MUST be shown with its name and its true thickness together. |
| C3 | A workshop term that is also a setting, such as kerf, grain, dado or FAS, MUST have a one-line explanation on hover. |
| V1 | A walk through the listed screens finds no nominal size without its true size and no listed term without its line. |
