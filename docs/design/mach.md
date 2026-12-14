# Machining annotations, casting

## Use cases

### UC-MACH-01 A plate with toleranced holes { #uc-mach-01 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| — | — | — | [SCR-MACH-01](#scr-mach-01), [SCR-MACH-02](#scr-mach-02), [SCR-MACH-03](#scr-mach-03), [SCR-MACH-04](#scr-mach-04) | — |

**Serves.** [F-MACH-1](../definition/features/mach.md#f-mach-1-metal-stock-library), [F-MACH-2](../definition/features/mach.md#f-mach-2-tolerances-and-iso-286-fits), [F-MACH-3](../definition/features/mach.md#f-mach-3-hole-wizard-with-thread-standards), [F-MACH-4](../definition/features/mach.md#f-mach-4-mark-as-machined) · **Satisfies.** F-MACH-1.AC1, F-MACH-1.AC2, F-MACH-1.AC3, F-MACH-2.AC1, F-MACH-2.AC2, F-MACH-2.AC3, F-MACH-2.AC4, F-MACH-3.AC1, F-MACH-3.AC2, F-MACH-3.AC3, F-MACH-3.AC4, F-MACH-4.AC1, F-MACH-4.AC2, F-MACH-4.AC3

**Goal.** Give a plate everything the shop must know (SRC-15#p9 UC-15).

**Preconditions.**

1. A Machining project is open.

**Trigger.** The member opens the Metal stock shelf.

**Main success scenario.**

1. On SCR-MACH-01 the member drags in a plate and types its length.
2. The member presses H; on SCR-MACH-03 picks Tapped, M5 × 0.8 and clicks four points.
3. The member selects a bore; on SCR-MACH-02 picks Press or H7 and reads the limits.
4. On SCR-MACH-04 the member marks the faces that will be machined.
5. The member makes the shop drawing.

**Alternatives and exceptions.**

- **2a** the drill would come out of the other side → the panel offers a through hole
- **3a** the bore is larger than 120 mm → the member types limits instead

**Postconditions and record.** A part with stock, threads, limits and machined faces, all of which the drawing shows.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-MACH-02 From finished part to pattern { #uc-mach-02 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| — | — | — | [SCR-MACH-05](#scr-mach-05) | [FL-MACH-01](#fl-mach-01) |

**Serves.** [F-MACH-5](../definition/features/mach.md#f-mach-5-casting-patterns) · **Satisfies.** F-MACH-5.AC1, F-MACH-5.AC2, F-MACH-5.AC3, F-MACH-5.AC4, F-MACH-5.AC5, F-MACH-5.AC6, F-MACH-5.AC7, F-MACH-5.AC8

**Goal.** Make a pattern that can be printed, pressed in sand and cast.

**Preconditions.**

1. The part is finished, its machined faces are marked and the Casting tool set is on.

**Trigger.** The member selects the part ▸ Casting ▸ Make pattern.

**Main success scenario.**

1. On SCR-MACH-05 the member sets metal and mould and clicks the parting face.
2. The member runs Draft check and adds 2° to the red faces.
3. The member sets the machining allowance and leaves small holes solid.
4. The member accepts the shrink value and runs Core check.
5. The member sends the pattern to the Print tab.

**Alternatives and exceptions.**

- **1a** the face is not flat → another face is asked for
- **2a** a face cannot take the draft → it stays red, with the reason
- **4a** the metal has no sourced value → the member types the space's own
- T1 — the member drags a face of the pattern later → the edit is refused with a way to the finished part

**Postconditions and record.** A pattern marked print, an as-cast shape for the CNC job, and the finished part as it was.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

## Flows

### FL-MACH-01 Pattern steps { #fl-mach-01 }

Use case [UC-MACH-02](#uc-mach-02) · screens [SCR-MACH-05](#scr-mach-05)

**Flow chart.**

```mermaid
flowchart TD
  N1(["Make pattern"])
  N2["Metal, mould and parting face"]
  N3{"Red faces in Draft check?"}
  N4["Add draft, or change the part"]
  N5["Machining allowance"]
  N6["Shrink"]
  N7{"Holes across the pull?"}
  N8{"Drill later or use a core?"}
  N9(["Print the pattern"]):::done
  N1 --> N2
  N2 --> N3
  N3 -- "yes" --> N4
  N3 -- "no" --> N5
  N4 --> N3
  N5 --> N6
  N6 --> N7
  N7 -- "yes" --> N8
  N7 -- "no" --> N9
  N8 -- "chosen" --> N9
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** Each step can be repeated; the pattern is worked out again from the finished part every time.

## Screens

### SCR-MACH-01 Metal stock shelf { #scr-mach-01 }

**Kind:** — · **Use cases:** [UC-MACH-01](#uc-mach-01) · **Status:** draft

**Purpose.** Works like the lumber shelf, so members learn it once.

**Mockup.** _To draw._

**States.**

- state no match: the search finds nothing → "No such size · Add your own"
- state error: the length is 0 or empty → red field, "Enter a length"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Shape buttons | — | "Flat bar", "Plate", "Round", "Square", "Tube", "Angle" with pictures |
| Size list | the shape's sizes | inch and metric groups; the project's units first |
| Alloy | — | "Aluminium 6061-T6", "Steel 1018", "Stainless 304", "Brass 360" |
| Length | — | a field that takes a formula |

</div>

**Entry and exit.**

- drag a size into the view, or double-click it → a bar at the origin, its length ready to type
- "Use this stock" → sets it for the selected part, as for wood

### SCR-MACH-02 Tolerance and fit { #scr-mach-02 }

**Kind:** — · **Use cases:** [UC-MACH-01](#uc-mach-01) · **Status:** draft

**Purpose.** Purpose first, code beside it, numbers always visible.

**Mockup.** _To draw._

**States.**

- state out of range: the size is outside the tables → "Fits cover 1 to 120 mm" and the typed types remain
- state error: the upper limit is below the lower → red, "The larger size goes on top"
- state not round: the dimension is not a diameter → "Fit" is grey, "Fits are for holes and shafts"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Tolerance type | a selected dimension | "None", "±", "Plus and minus", "Limits", "Fit" |
| Value fields | — | one or two numbers; the line "21.95 to 22.05" |
| Fit list | size and type of the geometry | rows by purpose: "Sliding · H7/g6", "Locating · H7/h6", "Press · H7/p6"; each with a one-line use |
| Code fields | — | "Hole H7", "Shaft g6" for those who know |
| Result | — | "22.000 to 22.021", and for a pair "gap 0.007 to 0.041" |
| Gap picture | a pair | hole and shaft in section, the gap magnified |

</div>

**Entry and exit.**

- entry: select a dimension, or a bore ▸ "Fit"
- choose a row → the label on the model changes at once, such as "Ø22 H7"
- Enter commits; Esc restores the former tolerance

### SCR-MACH-03 Hole wizard: threads and screws { #scr-mach-03 }

**Kind:** — · **Use cases:** [UC-MACH-01](#uc-mach-01) · **Status:** draft

**Purpose.** Adds the wall charts to the hole tool; placing and patterning holes stay as they are for every project type.

**Mockup.** _To draw._

**States.**

- state too deep: the drill would leave the part → amber, "The drill comes out the other side · Make it a through hole?"
- state own size: a value was typed over → "own size", with "Back to standard"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Type | — | "Clearance", "Tapped", "Counterbored", "Countersunk" as pictures in section |
| Standard | — | "Metric", "UNC", "UNF"; the project's units choose the first |
| Size | thread table | "M5 × 0.8", "#10-24", "1/4-20" |
| Depth | — | "Through" or a thread depth |
| Result | — | "Tap drill 4.2 mm, 12.4 deep" or "Hole 5.5, head 10" |
| Closeness | clearance holes | "Close", "Normal", "Loose" with the diameter |

</div>

**Entry and exit.**

- entry: H, or "Hole"; the screw sizes follow the plain hole's fields
- click points on the face → a hole at each

### SCR-MACH-04 Mark as machined { #scr-mach-04 }

**Kind:** — · **Use cases:** [UC-MACH-01](#uc-mach-01) · **Status:** draft

**Purpose.** One mark that three later tools read.

**Mockup.** _To draw._

**States.**

- state nothing selected: → "Pick the faces that will be machined"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Finish | — | "Ra 0.8", "Ra 1.6", "Ra 3.2", "Ra 6.3" with "smooth as ground" to "visible tool marks" |
| Faces list | marked faces | name and finish; hover highlights |
| Tint and symbol | marked faces in the view | pale green with a small finish symbol |

</div>

**Entry and exit.**

- entry: select faces ▸ "Mark as machined"
- click a marked face again in the tool → removes its mark
- "Show machined faces" in the view menu → tint on or off

### SCR-MACH-05 Casting { #scr-mach-05 }

**Kind:** — · **Use cases:** [UC-MACH-02](#uc-mach-02) · **Status:** draft

**Purpose.** The main risk in casting is editing the wrong body (SRC-22#p20). The switch says which state is on screen, and two of the three cannot be edited.

**Mockup.** _To draw._

**States.**

- state wrong face: the parting face is not flat → "Pick a flat face"
- state blocked edit: a pattern or as-cast face is dragged or edited → "Change the finished part; the pattern follows" with "Go to Finished"
- state no metal value: the metal has no shrink value → "No sourced value · Type your own"
- state mirrored copy: → amber "This mirrored copy needs its own pattern. Turn it round instead?" with "Rotate copy" and "Keep mirror"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| State switch | the cast part | "Finished · Pattern · As-cast"; each has its own colour and word in the view |
| Make pattern | — | "Metal" ("A356 aluminium"), "Mould" ("Green sand"), "Parting face", and an arrow for the pull direction |
| Draft check | pattern faces | green "Comes out cleanly", amber "Might drag", red "Will tear the sand", each with a hatch; "Add draft to red faces" with "2°" |
| Lift animation | — | a pattern lifting out of sand, shown on hover of a colour |
| Machining allowance | marked faces | list with "Allowance 2 mm"; "Small holes: Cast solid, drill later (under Ø12)" |
| Shrink | metal list | "A356: 1.3 %", its source, and "Use our measured value" |
| Core check | holes across the pull | per hole "Drill after casting" or "Sand core", with "A core is extra work; a small hole is quicker to drill" |

</div>

**Entry and exit.**

- entry: select a part ▸ "Casting" ▸ "Make pattern" (with the Casting tool set)
- the five steps are listed as a step card and tick off
- the switch changes what is shown, never what is stored

## UX requirements

### UXR-MACH-001 Standards are shown by name { #uxr-mach-001 }

Members check numbers against the chart on the wall. The app must say which chart it used.

| | Statement |
|---|---|
| C1 | Every value taken from a standard or a chart MUST show on hover where it comes from, such as "ISO 286-2" or "ISO 273, normal". |
| C2 | A value the member typed over MUST be marked as their own, with a way back to the standard one. |
| V1 | Hovering each result on the two screens names a source; typing over one shows the mark. |
