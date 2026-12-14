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
| All personas | — | — | [DLG-MOTION-02](#dlg-motion-02), [SCR-MOTION-02](#scr-motion-02) | — |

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
| All personas | — | — | [SCR-MOTION-01](#scr-motion-01) | — |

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
| All personas | — | — | [DLG-MOTION-03](#dlg-motion-03), [DLG-MOTION-04](#dlg-motion-04), [DLG-MOTION-05](#dlg-motion-05), [DLG-MOTION-01](#dlg-motion-01) | — |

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
| All personas | — | — | [DLG-MOTION-06](#dlg-motion-06) | — |

**Serves.** [F-MOT-4](../definition/features/mot.md#f-mot-4-spring-and-lift-hardware-check) · **Satisfies.** F-MOT-4.AC1, F-MOT-4.AC2, F-MOT-4.AC3, F-MOT-4.AC4

**Goal.** Choose lift hardware that suits the panel it carries.

**Preconditions.**

1. The moving panel has a material.

**Trigger.** The member drags Lift-top mechanism, spring assist (pair) onto the panel.

**Main success scenario.**

1. The member snaps the base plates to the frame; the mounting rules are shown (DLG-MOTION-06).
2. The member reads the weight bar, which is amber: 10.2 lb against 14 to 22 lb.
3. The member clicks Use the light-duty mechanism, and the bar turns green.
4. The member drags the panel up and checks the clearance.

**Alternatives and exceptions.**

- **2a** the panel has no material → "Weight unknown. Set a material for Lift panel."
- **3a** no model in the library suits → the bar stays as it is, and the dialog says what range to look for.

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

## Screens

### DLG-MOTION-01 Gear pair { #dlg-motion-01 }

**Kind:** Panel · **Use cases:** [UC-MOTION-01](#uc-motion-01), [UC-MOTION-04](#uc-motion-04) · **Status:** draft

**Purpose.** Starts from what members know, the ratio, and keeps engineering terms one click away.

**Mockup.** _To draw._

**States.**

- state fits: → E8 with a check mark
- state does not fit: → E7, and OK unavailable

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Ratio | member | First field, such as 3 : 1 |
| Tooth size | member | Fine, Medium or Coarse, with the module beside it and "At least 12 teeth on this printer" |
| Teeth | result | 20 and 60, editable |
| Place on | pick | A face, or two shafts; with two shafts the distance is fixed and shown with a lock |
| Distance | result | "40 mm between centres" |
| More | member | Module, Pressure angle and Backlash, each explained in one line on hover; backlash reads "from your printer" |
| Offers | fit result | Buttons such as "2.48 : 1 (23 and 57 teeth)" and "Coarse teeth" |
| Mesh preview | geometry | Both gears drawn meshing, with the contact enlarged |
| Kind | - | Spur by default; Bevel, Worm and Cam open with their own fields |

</div>

**Entry and exit.**

- entry: Gear ▸ Pair in the Motion tools
- Dragging the pinion in the viewport moves it around the large gear at a fixed distance

### DLG-MOTION-02 Belt drive { #dlg-motion-02 }

**Kind:** Panel · **Use cases:** [UC-MOTION-02](#uc-motion-02) · **Status:** draft

**Purpose.** Three clicks give a belt that fits, its length and the numbers for the firmware.

**Mockup.** _To draw._

**States.**

- state picking: → the next pick is named, such as "Now click the idler"
- state not lined up: → "The pulleys are 3 mm out of line" with Line up pulleys
- state blocked: → the part that the belt passes through is named and drawn in red

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Pulley, Idler, Clamp on | picks | Three picks in order, each named when it is made |
| Belt | library | Open belt with clamp, or Closed loop |
| Ratio | result | "40 mm per motor turn" |
| Length | result | Loop 1,370 mm, and Buy 1,450 mm |
| For the firmware | motor and microstepping | "80 steps per mm" with a microstepping list, 1/16 by default |
| Idler move | closed loop | "Move the idler 2.0 mm away from the motor" with Move it |

</div>

**Entry and exit.**

- entry: Belt drive in the Motion tools or the Links menu

### DLG-MOTION-03 Linkage { #dlg-motion-03 }

**Kind:** Panel · **Use cases:** [UC-MOTION-04](#uc-motion-04) · **Status:** draft

**Purpose.** Names what the lengths will do before anything is built.

**Mockup.** _To draw._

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

**Mockup.** _To draw._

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

**Mockup.** _To draw._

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

**Purpose.** Compares the part on the screen with the hardware to be bought.

**Mockup.** _To draw._

**States.**

- state good: the weight is in range → green band, check mark and "Good match"
- state poor: outside the range, but not dangerous → amber with an exclamation circle
- state bad: too heavy, or far too light → red with a warning triangle
- state unknown: no material → "Weight unknown. Set a material for Lift panel."

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Weight bar | moving part and spring range | The range drawn as a band with the weight as a marker, and the numbers "10.2 lb · range 14 to 22 lb" |
| What it means | result | "The panel is lighter than the spring range, so it would rise a little on its own." |
| Suggestion | library | "Use the light-duty mechanism (its range includes 10.2 lb)" as a button |
| Mounting rules | library part | The maker's rules, such as "Set back 1 1/2 in from the front edge" |

</div>

**Entry and exit.**

- entry: opens when a part with a spring range is inserted, and from its right-click menu

### SCR-MOTION-01 Motion panel { #scr-motion-01 }

**Kind:** Panel · **Use cases:** [UC-MOTION-03](#uc-motion-03) · **Status:** draft

**Purpose.** One click for the usual tests, with the plot and the model always showing the same moment.

**Mockup.** _To draw._

**States.**

- state empty: no joint can move → "Nothing can move yet. Add a joint." with Joint
- state clean: → "No collisions" with a check mark, and any tight clearances below it
- state collision: → playback stopped at the first contact, parts outlined in red with hatching
- state out of date: → plot greyed with Run again
- state stuck: the mechanism cannot reach the end → "The crank stops at 118°"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Quick tests | joints | Test full travel, One turn of motor, and Press buttons |
| Play and speed | study | Play, Pause, and 0.25× to 4× |
| Plot | joint values | Any joint's value over the study, with its lowest, highest and range, such as "swings 43°" |
| Scrubber | study time | Under the plot and on the same scale; dragging it moves the model |
| Collision check | member | On by default, with Include reference parts |
| Results | checks | Collisions with parts and time, then tight clearances such as "Camera is 12 mm from Idler end plate at 500 mm" |
| Custom | member | Values of each joint over time, for members who want them |
| Run again | study | Appears when a parameter has changed since the run |

</div>

**Entry and exit.**

- entry: Motion in the Assembly toolbar
- Clicking a result moves the scrubber to its moment

### SCR-MOTION-02 Links and drive { #scr-motion-02 }

**Kind:** Panel · **Use cases:** [UC-MOTION-01](#uc-motion-01), [UC-MOTION-02](#uc-motion-02) · **Status:** draft

**Purpose.** Everything about how one movement drives another, and the numbers that the firmware needs.

**Mockup.** _To draw._

**States.**

- state linked: → details as above
- state incomplete: a linked joint was deleted → red triangle with Repair or Delete link
- state loop: the new link would fight another → "This joint is already driven by Belt drive" and it is not added

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Links menu | - | Gear pair, Belt drive, Lead screw, and Rack and pinion |
| Link details | link | The parts, the ratio or travel per turn, and Reverse direction |
| For the firmware | motor | Steps per mm or per degree, with microstepping |
| Drive | motor or joint | Speed from the part, such as 60 rpm, editable, with a Turn handle to move it by hand |
| Drive together | several screws | Ties screws to one motion |
| Check mesh | gear link | Runs one full turn and reports |
| Drive this gear | gear's right-click menu | Motor list, with the slot length, ±1.5 mm by default |
| Rail-end snap | motor near a rail | Belt side: Front or Back, and a dimension that can be dragged or typed |

</div>

**Entry and exit.**

- entry: click a link in the Joints list, or the Links menu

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
