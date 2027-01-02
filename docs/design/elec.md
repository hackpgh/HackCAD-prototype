# Board, breadboard, schematic

## Use cases

### UC-ELEC-01 Fit an enclosure around a board { #uc-elec-01 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [DLG-ELEC-03](#dlg-elec-03), [DLG-ELEC-04](#dlg-elec-04), [SCR-ELEC-02](#scr-elec-02) | [FL-ELEC-05](#fl-elec-05) |

**Serves.** [F-ELEC-5](../definition/features/elec.md#f-elec-5-enclosure-from-board-place-from-case) · **Satisfies.** F-ELEC-5.AC1, F-ELEC-5.AC2, F-ELEC-5.AC3, F-ELEC-5.AC4, F-ELEC-5.AC5, F-ELEC-5.AC6

**Goal.** Print a case that fits the board, its ports and its buttons.

**Preconditions.**

1. The project has a board, a linked board, a reference board or a mounting plate.

**Trigger.** The member clicks Enclosure, or right-clicks the board and chooses Enclosure from board.

**Main success scenario.**

1. The member picks the board; DLG-ELEC-03 shows a preview with standoffs under the mounting holes.
2. The member checks wall, clearance, standoffs and lid, which are filled in from the printer profile.
3. The member checks the list of openings, one for each port that meets a wall.
4. The member clicks OK; the base and the lid appear with the print chip.
5. For a board with buttons, the member chooses Cutout ▸ From board and picks the shell; DLG-ELEC-04 lists the controls.
6. The member watches the section while setting the clearance, and clicks OK.

**Alternatives and exceptions.**

- **3a** a port is not wanted → the member unticks it and its opening disappears.
- **3b** a port does not reach the wall → it is listed with its distance and left unticked; the member moves the part or adds a sketch on the wall.
- **1a** the board has no mounting holes → corner supports are used, and the dialog says so.
- **6a** the cap would sit below the case → the row is amber and suggests a taller cap or a thinner shell.

**Postconditions and record.** The project has a base and a lid that follow the board. History shows one Enclosure feature and, for buttons, one Cutout feature.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-ELEC-02 Link a KiCad board or draw a simple one { #uc-elec-02 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [DLG-ELEC-01](#dlg-elec-01), [SCR-ELEC-02](#scr-elec-02), [SCR-ELEC-04](#scr-elec-04) | [FL-ELEC-01](#fl-elec-01) |

**Serves.** [F-ELEC-1](../definition/features/elec.md#f-elec-1-kicad-board-link), [F-ELEC-2](../definition/features/elec.md#f-elec-2-in-app-12-layer-boards-and-route-assist) · **Satisfies.** F-ELEC-1.AC1, F-ELEC-1.AC2, F-ELEC-2.AC1, F-ELEC-2.AC2, F-ELEC-2.AC4, F-ELEC-2.AC5, F-ELEC-2.AC6, F-ELEC-2.AC9

**Goal.** Have a board in the project, ready for a case and, if it is drawn here, for the mill.

**Preconditions.**

1. The project has the Electronics tools.

**Trigger.** The member clicks Board in the Electronics toolbar.

**Main success scenario.**

1. The member chooses Draw a board here in DLG-ELEC-01 and clicks Continue.
2. In SCR-ELEC-02 the member drags a rectangle and types 220, 88 and 22 for width, height and corner radius, and checks Layers.
3. The member drags parts from the library, types exact centres where needed, and puts the controller on the bottom with F.
4. The member selects a net and clicks Assist, or draws the trace by hand, until no airwires are left.
5. The member clicks Design check; it reports 0 errors and 0 unrouted.
6. The member clicks Board to 3D and checks the heights.
7. The member clicks Mill this board; the CAM tab opens with the job.

**Alternatives and exceptions.**

- **1a** the board is made by a fab house → the member chooses Link a KiCad file and picks the file; the board appears with the violet chip Linked · KiCad, and steps S2 to S5 and S7 are skipped.
- **1b** the file's KiCad version is not supported → the dialog explains it and suggests a STEP export.
- **3a** the board has more than 50 connections → SCR-ELEC-02 suggests KiCad; the member can carry on.
- **4a** Assist finds no path → nothing changes; the nets in the way are named and Make jumper is offered.
- **7a** the design check has errors → the board stays open with the errors listed.
- **7b** the bit cannot cut a gap → the gap is marked on the board, and a finer bit is offered.

**Postconditions and record.** The project has a board that enclosures and assemblies can use. A drawn board also has a milling job tied to it.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-ELEC-03 Plan and test a circuit on a breadboard { #uc-elec-03 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [DLG-ELEC-01](#dlg-elec-01), [SCR-ELEC-01](#scr-elec-01) | [FL-ELEC-02](#fl-elec-02) |

**Serves.** [F-ELEC-3](../definition/features/elec.md#f-elec-3-one-netlist-three-views-proto-boards) · **Satisfies.** F-ELEC-3.AC1, F-ELEC-3.AC2, F-ELEC-3.AC3, F-ELEC-3.AC4, F-ELEC-3.AC5, F-ELEC-3.AC8, F-ELEC-3.AC9, F-ELEC-3.AC13

**Goal.** Plan the circuit so that it works when it is built exactly as drawn.

**Preconditions.**

1. An Electronics project is open.

**Trigger.** The member clicks Board and chooses Proto board ▸ Half breadboard ▸ Add board.

**Main success scenario.**

1. The member drags an Arduino Nano across the centre channel; the 30 holes glow green.
2. The member lays R1 across columns 18 to 22, types 220 Ω, and places the LED, the button, the sensor and R2.
3. The member points at a hole to see what it is joined to.
4. The member pastes the circuit's pin list, or starts wiring; the Wires panel lists what is still to make.
5. The member presses W; the next connection's two strips light up, and the member clicks a free hole in each.
6. The member repeats S5 until the status block reads "0 unmade".

**Alternatives and exceptions.**

- **2a** both leads of R1 are in one column → the ghost turns red with the reason and cannot be dropped.
- **5a** the member wants to do another connection first → Tab skips to the next.
- **5b** the wire would join two named nets → it is not added, and the hint bar says which nets.
- T1 — the circuit is to be soldered → the member adds a Perfboard or Stripboard; the parts are in Parts to place, and bridges or cuts are made on the underside.
- **6a** the member wants to simulate first → Export circuit saves the file for HackBench.

**Postconditions and record.** The breadboard layout has every part and connection, and the netlist holds the circuit.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-ELEC-04 Promote a breadboard and finish the board { #uc-elec-04 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-ELEC-01](#scr-elec-01), [DLG-ELEC-02](#dlg-elec-02), [SCR-ELEC-02](#scr-elec-02), [SCR-ELEC-05](#scr-elec-05) | [FL-ELEC-03](#fl-elec-03) |

**Serves.** [F-ELEC-4](../definition/features/elec.md#f-elec-4-promote-and-auto-layout), [F-ELEC-2](../definition/features/elec.md#f-elec-2-in-app-12-layer-boards-and-route-assist) · **Satisfies.** F-ELEC-4.AC1, F-ELEC-4.AC2, F-ELEC-4.AC3, F-ELEC-4.AC4, F-ELEC-4.AC5, F-ELEC-4.AC6, F-ELEC-4.AC7, F-ELEC-4.AC8, F-ELEC-4.AC9, F-ELEC-2.AC7, F-ELEC-2.AC8

**Goal.** Turn a working breadboard into a board that can be milled.

**Preconditions.**

1. The project has a breadboard layout.

**Trigger.** The member clicks Promote ▸ Milled board in SCR-ELEC-01.

**Main success scenario.**

1. In DLG-ELEC-02 the member picks the 70 × 50 mm blank, keeps Single-sided and Fewest jumpers, and clicks Promote.
2. The board opens in SCR-ELEC-02 with the parts arranged as on the breadboard; auto layout runs.
3. The member reads the result card: 9 of 10 routed, and 5V has to cross D2.
4. The member drags S1; its traces follow, and a clash with A0 is hatched red with a fix chip beside it.
5. The member clicks Move S1 back on the chip.
6. The member selects the 5V airwire and presses J; a jumper with two pads completes the board.
7. The design check passes.

**Alternatives and exceptions.**

- **1a** the parts do not fit the blank → the dialog gives the smallest size that fits.
- **2a** auto layout is not available yet, or was stopped → the connections are airwires, and the member routes them with Assist.
- **3a** the member does not like the result → Try again or Smaller board.
- **5a** the member prefers another fix → more ▾ offers Re-route these two and Make a jumper.
- **6a** the member later wants copper again → Make trace puts the trace back if there is a path.

**Postconditions and record.** A milled board with all 10 connections and one jumper is in the project; the breadboard is unchanged.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-ELEC-05 Check the circuit in another view { #uc-elec-05 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-ELEC-01](#scr-elec-01), [SCR-ELEC-02](#scr-elec-02), [SCR-ELEC-03](#scr-elec-03) | [FL-ELEC-06](#fl-elec-06) |

**Serves.** [F-ELEC-3](../definition/features/elec.md#f-elec-3-one-netlist-three-views-proto-boards) · **Satisfies.** F-ELEC-3.AC6, F-ELEC-3.AC7, F-ELEC-3.AC10, F-ELEC-3.AC11, F-ELEC-3.AC12

**Goal.** See the same circuit as a schematic, a breadboard or a board.

**Preconditions.**

1. The netlist has parts.

**Trigger.** The member clicks another view in the switcher.

**Main success scenario.**

1. The member clicks Schematic; SCR-ELEC-03 shows the circuit with ANSI symbols.
2. The member selects R1; it lights up here, on the breadboard and in the tree.
3. The member drags a symbol to tidy the drawing.
4. The member clicks Split to see the schematic beside the board.

**Alternatives and exceptions.**

- **1a** the project has no breadboard → Show as breadboard draws one from the netlist; it is kept and can be tidied.
- **2a** a view lacks a connection or has one too many → a dashed line or an "Extra connection" marker shows it.
- **3a** the member tries to change a connection → the hint bar says that the schematic is read-only.

**Postconditions and record.** Nothing in the circuit has changed; symbol positions and the breadboard picture are kept in the project.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-ELEC-06 Wire modules and configure the machine { #uc-elec-06 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-ELEC-06](#scr-elec-06), [SCR-ELEC-07](#scr-elec-07), [SCR-ELEC-09](#scr-elec-09), [DLG-ELEC-05](#dlg-elec-05) | [FL-ELEC-04](#fl-elec-04) |

**Serves.** [F-ELEC-6](../definition/features/elec.md#f-elec-6-wiring-list-pin-map-and-machine-config-export), [F-ELEC-7](../definition/features/elec.md#f-elec-7-electronics-part-checks-cables-and-helpers) · **Satisfies.** F-ELEC-6.AC1, F-ELEC-6.AC2, F-ELEC-6.AC3, F-ELEC-6.AC4, F-ELEC-6.AC5, F-ELEC-6.AC6, F-ELEC-6.AC7, F-ELEC-7.AC1, F-ELEC-7.AC2, F-ELEC-7.AC3, F-ELEC-7.AC4

**Goal.** Know every wire of the machine, and give the firmware the same pins and numbers.

**Preconditions.**

1. The modules and motors are placed in the project.

**Trigger.** The member clicks Wiring.

**Main success scenario.**

1. The member chooses Preset ▸ 2-axis stepper controller; motors, drivers and controller are wired.
2. The member clicks the limit switch and then the controller pin it uses.
3. HackCAD asks how the pan motor's cable travels; the member chooses Cable chain.
4. The member checks the pins in SCR-ELEC-07 and changes one.
5. The member clicks Design check and reads SCR-ELEC-09.
6. The member clicks Export config, chooses FluidNC and saves the file.

**Alternatives and exceptions.**

- **1a** a part the preset needs is missing → the panel says which and offers to add it.
- **2a** there are many connections → the member pastes a pin list; lines with problems are listed.
- **4a** an analog part has no analog pin → an ADC is added and connected over I²C.
- **5a** the E-stop only goes to a controller pin → an error tells the member to wire it through a relay.
- **5b** a battery pocket is not confirmed → the checklist stays amber until its three points are ticked.
- **6a** the project is Arduino code rather than a machine → Export as Arduino header in SCR-ELEC-07.

**Postconditions and record.** The wiring list has a length for each wire and the BOM includes 10% spare; the exported file matches the model.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-ELEC-07 Mount modules and boards that are not in the library { #uc-elec-07 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [DLG-ELEC-06](#dlg-elec-06), [DLG-ELEC-07](#dlg-elec-07), [DLG-ELEC-08](#dlg-elec-08), [SCR-ELEC-09](#scr-elec-09) | [FL-ELEC-07](#fl-elec-07) |

**Serves.** [F-ELEC-9](../definition/features/elec.md#f-elec-9-modules-and-measured-boards-on-a-mounting-plate), [F-ELEC-7](../definition/features/elec.md#f-elec-7-electronics-part-checks-cables-and-helpers) · **Satisfies.** F-ELEC-9.AC1, F-ELEC-9.AC2, F-ELEC-9.AC3, F-ELEC-9.AC4, F-ELEC-9.AC5, F-ELEC-7.AC5, F-ELEC-7.AC6, F-ELEC-7.AC7

**Goal.** Hold ready-made boards in place without measuring hole patterns by hand.

**Preconditions.**

1. A project with the Electronics tools.

**Trigger.** The member drags modules from the Electronics shelf into the view.

**Main success scenario.**

1. The member clicks Mounting plate; DLG-ELEC-06 shows a plate with a standoff under every hole.
2. The member checks that modules which were too close have moved apart to 2 mm.
3. The member clicks OK; the plate appears with the print chip.

**Alternatives and exceptions.**

- T1 — there is one module and a body to hold it → the member drops it on the body's floor and chooses Part + standoffs; Design check reports the clearance.
- T1 — the board is not in the library → the member chooses Reference board in DLG-ELEC-07 and types its size, holes and ports.
- X2 — the member has no callipers → Board from photo traces a photo over a ruler; the member then types the true size.
- T1 — the display is not in the library → Measure my display in DLG-ELEC-08 asks for seven readings.

**Postconditions and record.** The boards are in the project with their real holes and ports, ready for a case.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-ELEC-08 Keep a case in step with KiCad { #uc-elec-08 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-ELEC-04](#scr-elec-04), [SCR-ELEC-02](#scr-elec-02) | [FL-ELEC-08](#fl-elec-08) |

**Serves.** [F-ELEC-1](../definition/features/elec.md#f-elec-1-kicad-board-link) · **Satisfies.** F-ELEC-1.AC3, F-ELEC-1.AC4, F-ELEC-1.AC6, F-ELEC-1.AC7

**Goal.** Get a new board revision into the project without redoing the case.

**Preconditions.**

1. The project has a linked board.

**Trigger.** The member saves the board in KiCad.

**Main success scenario.**

1. HackCAD reloads the board, and the banner in SCR-ELEC-04 says what changed.
2. The member clicks Show changes and looks at the moved parts.
3. The member checks the case, whose openings have moved with the connectors.

**Alternatives and exceptions.**

- **1a** the file was moved or deleted → the last version stays, and the banner offers Locate file.
- **1b** the file is half written or damaged → the last good version stays, and the reload is tried again.
- **3a** a connector was removed in KiCad → its opening turns red in History and is named in the banner.
- **2a** the member wants to change the board here → Make a copy creates an editable board that no longer follows KiCad.

**Postconditions and record.** The board and the case match the KiCad file.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-ELEC-09 Place a part from the case { #uc-elec-09 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-ELEC-02](#scr-elec-02) | [FL-ELEC-09](#fl-elec-09) |

**Serves.** [F-ELEC-5](../definition/features/elec.md#f-elec-5-enclosure-from-board-place-from-case) · **Satisfies.** F-ELEC-5.AC7, F-ELEC-5.AC8, F-ELEC-5.AC9, F-ELEC-5.AC10

**Goal.** Make a screen or button sit exactly at its opening.

**Preconditions.**

1. The project has a case with openings and a board with the part.

**Trigger.** The member selects the display on the board.

**Main success scenario.**

1. The member clicks Place from case; the case's openings light up.
2. The member clicks the screen window; the display is centred on it and its chip reads Case → Part.
3. The member does the same for the buttons and the stick.

**Alternatives and exceptions.**

- **2a** the part's position should decide instead → the member clicks the arrow; the chip reads Part → Case and the opening follows the part, when it was cut from a sketch of its own.
- X1 — the case already depends on that part in another way → the change is refused with both names.
- P1 — there is no case yet → the case outline ghost is shown around the board while the controls are placed.
- P1 — the member wants a finished start → the Handheld sample from the gallery opens as a copy with all of this done.
- **2b** the opening is changed so much later that it is no longer found → the part stays where it is, and the panel offers to pick an opening again.

**Postconditions and record.** The parts are positioned from the case, follow it when it changes, and are not dragged away by accident.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-ELEC-10 Build the board at the bench { #uc-elec-10 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-ELEC-08](#scr-elec-08) | [FL-ELEC-10](#fl-elec-10) |

**Serves.** [F-ELEC-8](../definition/features/elec.md#f-elec-8-printable-build-sheet) · **Satisfies.** F-ELEC-8.AC1, F-ELEC-8.AC2, F-ELEC-8.AC3, F-ELEC-8.AC4, F-ELEC-8.AC5

**Goal.** Solder every part in the right place without the computer.

**Preconditions.**

1. The project has a finished board or proto-board layout.

**Trigger.** The member clicks Build sheet.

**Main success scenario.**

1. The member checks the top view and the mirrored underside in SCR-ELEC-08.
2. The member checks that the listed jumper lengths are in stock.
3. The member clicks Print at 1:1, and measures the 50 mm line on the paper.
4. The member lays the board on the paper and solders in the printed order: J1, U1, R1, R2, D1, S1, LDR1.

**Alternatives and exceptions.**

- **1a** connections are still open → the sheet says how many.
- **3a** the line is not 50 mm → the printer scaled the page; the member prints again at 100%.

**Postconditions and record.** A soldered board.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

## Flows

### FL-ELEC-01 Get a board into the project { #fl-elec-01 }

Use case [UC-ELEC-02](#uc-elec-02) · screens [DLG-ELEC-01](#dlg-elec-01), [SCR-ELEC-02](#scr-elec-02), [SCR-ELEC-04](#scr-elec-04)

**Flow chart.**

```mermaid
flowchart TD
  N1(["Board"])
  N2{"Who makes the board?"}
  N3["Draw outline, place parts"]
  N4["Route with Assist or by hand"]
  N5[["Design check clean?"]]:::gate
  N6["Board to 3D"]
  N7["Mill this board"]
  N8{"Can the file be read?"}
  N9["Export STEP in KiCad and link it"]
  N10["Linked read-only board"]
  N11(["Board ready for a case"]):::done
  N1 --> N2
  N2 -- "I mill it here" --> N3
  N2 -- "a fab house, from KiCad" --> N8
  N3 --> N4
  N4 --> N5
  N5 -- "yes" --> N6
  N5 -- "no" --> N4
  N6 --> N7
  N7 --> N11
  N8 -- "yes" --> N10
  N8 -- "no" --> N9
  N9 --> N8
  N10 --> N11
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** Both routes end with the same kind of board, so the enclosure steps do not depend on the route.

### FL-ELEC-02 Wire the next connection { #fl-elec-02 }

Use case [UC-ELEC-03](#uc-elec-03) · screens [DLG-ELEC-01](#dlg-elec-01), [SCR-ELEC-01](#scr-elec-01)

**Flow chart.**

```mermaid
flowchart TD
  N1(["Wire (W)"])
  N2{"Connections left?"}
  N3["Light up the next two strips"]
  N4{"What does the member do?"}
  N5{"Would it join two named nets?"}
  N6["Move to the following connection"]
  N7["Refuse and name both nets"]
  N8["Add the wire and tick its row"]
  N9(["Status block shows the count"]):::done
  N1 --> N2
  N2 -- "yes" --> N3
  N2 -- "none" --> N9
  N3 --> N4
  N4 -- "clicks two holes" --> N5
  N4 -- "Tab" --> N6
  N4 -- "Esc" --> N9
  N5 -- "yes" --> N7
  N5 -- "no" --> N8
  N6 --> N3
  N7 --> N3
  N8 --> N2
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** The wire tool stays on and leads from one connection to the next until nothing is left or the member stops.

### FL-ELEC-03 From breadboard to a clean board { #fl-elec-03 }

Use case [UC-ELEC-04](#uc-elec-04) · screens [SCR-ELEC-01](#scr-elec-01), [DLG-ELEC-02](#dlg-elec-02), [SCR-ELEC-02](#scr-elec-02), [SCR-ELEC-05](#scr-elec-05)

**Flow chart.**

```mermaid
flowchart TD
  N1(["Promote"])
  N2{"Do the parts fit the blank?"}
  N3["Place parts, then route"]
  N4{"All connections made?"}
  N5{"What next?"}
  N6["Add pads and wire"]
  N7["Move parts, Assist"]
  N8[["Overlaps and design check clear?"]]:::gate
  N10["Use a fix on the chip"]
  N9(["Mill this board"]):::done
  N1 --> N2
  N2 -- "yes" --> N3
  N2 -- "no, pick another" --> N1
  N3 --> N4
  N4 -- "yes" --> N8
  N4 -- "no" --> N5
  N5 -- "Try again" --> N3
  N5 -- "Make jumper" --> N6
  N5 -- "Route by hand" --> N7
  N6 --> N8
  N7 --> N8
  N8 -- "yes" --> N9
  N8 -- "no" --> N10
  N10 --> N8
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** The same loop serves auto layout and hand routing. A board leaves it only when nothing overlaps and the design check passes.

### FL-ELEC-04 Wire a moving or unsafe part { #fl-elec-04 }

Use case [UC-ELEC-06](#uc-elec-06) · screens [SCR-ELEC-06](#scr-elec-06), [SCR-ELEC-07](#scr-elec-07), [SCR-ELEC-09](#scr-elec-09), [DLG-ELEC-05](#dlg-elec-05)

**Flow chart.**

```mermaid
flowchart TD
  N1(["Wiring"])
  N2["Preset, click or paste connections"]
  N3{"Does one end move?"}
  N4{"How does the cable travel?"}
  N5["Size the chain from travel and bend"]
  N6[["Design check clean?"]]:::gate
  N7["Export pins or config"]
  N8(["Bench and firmware agree"]):::done
  N1 --> N2
  N2 --> N3
  N3 -- "yes" --> N4
  N3 -- "no" --> N6
  N4 -- "cable chain" --> N5
  N4 -- "free cable" --> N6
  N5 --> N6
  N6 -- "yes" --> N7
  N6 -- "no" --> N2
  N7 --> N8
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** The question about the cable is asked only when a joint can move one of its ends.

### FL-ELEC-05 Fit an enclosure around a board { #fl-elec-05 }

Use case [UC-ELEC-01](#uc-elec-01) · screens [DLG-ELEC-03](#dlg-elec-03), [DLG-ELEC-04](#dlg-elec-04), [SCR-ELEC-02](#scr-elec-02)

**Flow chart.**

```mermaid
flowchart TD
  N1(["The member clicks Enclosure, or right-clicks the board and chooses Enclosure…"])
  N2["The member picks the board; DLG-ELEC-03 shows a preview with standoffs under…"]
  N3{"the board has no mounting holes?"}
  N4["The member checks wall, clearance, standoffs and lid, which are filled in…"]
  N5["The member checks the list of openings, one for each port that meets a wall"]
  N6{"a port is not wanted?"}
  N7{"a port does not reach the wall?"}
  N8["The member clicks OK; the base and the lid appear with the print chip"]
  N9["For a board with buttons, the member chooses Cutout ▸ From board and picks…"]
  N10["The member watches the section while setting the clearance, and clicks OK"]
  N11{"the cap would sit below the case?"}
  N12(["The project has a base and a lid that follow the board. History shows one…"]):::done
  N13(["corner supports are used, and the dialog says so"]):::done
  N14(["the member unticks it and its opening disappears"]):::done
  N15(["it is listed with its distance and left unticked; the member moves the part…"]):::done
  N16(["the row is amber and suggests a taller cap or a thinner shell"]):::done
  N1 --> N2
  N2 --> N3
  N3 -- "yes" --> N13
  N3 -- "no" --> N4
  N4 --> N5
  N5 --> N6
  N6 -- "yes" --> N14
  N6 -- "no" --> N7
  N7 -- "yes" --> N15
  N7 -- "no" --> N8
  N8 --> N9
  N9 --> N10
  N10 --> N11
  N11 -- "yes" --> N16
  N11 -- "no" --> N12
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** _Timing, concurrency, what happens when the app is closed mid-task._

### FL-ELEC-06 Check the circuit in another view { #fl-elec-06 }

Use case [UC-ELEC-05](#uc-elec-05) · screens [SCR-ELEC-01](#scr-elec-01), [SCR-ELEC-02](#scr-elec-02), [SCR-ELEC-03](#scr-elec-03)

**Flow chart.**

```mermaid
flowchart TD
  N1(["The member clicks another view in the switcher"])
  N2["The member clicks Schematic; SCR-ELEC-03 shows the circuit with ANSI symbols"]
  N3{"the project has no breadboard?"}
  N4["The member selects R1; it lights up here, on the breadboard and in the tree"]
  N5{"a view lacks a connection or has one too many?"}
  N6["The member drags a symbol to tidy the drawing"]
  N7{"the member tries to change a connection?"}
  N8["The member clicks Split to see the schematic beside the board"]
  N9(["Nothing in the circuit has changed; symbol positions and the breadboard…"]):::done
  N10(["Show as breadboard draws one from the netlist; it is kept and can be tidied"]):::done
  N11(["a dashed line or an 'Extra connection' marker shows it"]):::done
  N12(["the hint bar says that the schematic is read-only"]):::done
  N1 --> N2
  N2 --> N3
  N3 -- "yes" --> N10
  N3 -- "no" --> N4
  N4 --> N5
  N5 -- "yes" --> N11
  N5 -- "no" --> N6
  N6 --> N7
  N7 -- "yes" --> N12
  N7 -- "no" --> N8
  N8 --> N9
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** _Timing, concurrency, what happens when the app is closed mid-task._

### FL-ELEC-07 Mount modules and boards that are not in the library { #fl-elec-07 }

Use case [UC-ELEC-07](#uc-elec-07) · screens [DLG-ELEC-06](#dlg-elec-06), [DLG-ELEC-07](#dlg-elec-07), [DLG-ELEC-08](#dlg-elec-08), [SCR-ELEC-09](#scr-elec-09)

**Flow chart.**

```mermaid
flowchart TD
  N1(["The member drags modules from the Electronics shelf into the view"])
  N2["The member clicks Mounting plate; DLG-ELEC-06 shows a plate with a standoff…"]
  N3["The member checks that modules which were too close have moved apart to 2 mm"]
  N4["The member clicks OK; the plate appears with the print chip"]
  N5(["The boards are in the project with their real holes and ports, ready for a…"]):::done
  N1 --> N2
  N2 --> N3
  N3 --> N4
  N4 --> N5
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** _Timing, concurrency, what happens when the app is closed mid-task._

### FL-ELEC-08 Keep a case in step with KiCad { #fl-elec-08 }

Use case [UC-ELEC-08](#uc-elec-08) · screens [SCR-ELEC-04](#scr-elec-04), [SCR-ELEC-02](#scr-elec-02)

**Flow chart.**

```mermaid
flowchart TD
  N1(["The member saves the board in KiCad"])
  N2["HackCAD reloads the board, and the banner in SCR-ELEC-04 says what changed"]
  N3{"the file was moved or deleted?"}
  N4{"the file is half written or damaged?"}
  N5["The member clicks Show changes and looks at the moved parts"]
  N6{"the member wants to change the board here?"}
  N7["The member checks the case, whose openings have moved with the connectors"]
  N8{"a connector was removed in KiCad?"}
  N9(["The board and the case match the KiCad file"]):::done
  N10(["the last version stays, and the banner offers Locate file"]):::done
  N11(["the last good version stays, and the reload is tried again"]):::done
  N12(["Make a copy creates an editable board that no longer follows KiCad"]):::done
  N13(["its opening turns red in History and is named in the banner"]):::done
  N1 --> N2
  N2 --> N3
  N3 -- "yes" --> N10
  N3 -- "no" --> N4
  N4 -- "yes" --> N11
  N4 -- "no" --> N5
  N5 --> N6
  N6 -- "yes" --> N12
  N6 -- "no" --> N7
  N7 --> N8
  N8 -- "yes" --> N13
  N8 -- "no" --> N9
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** _Timing, concurrency, what happens when the app is closed mid-task._

### FL-ELEC-09 Place a part from the case { #fl-elec-09 }

Use case [UC-ELEC-09](#uc-elec-09) · screens [SCR-ELEC-02](#scr-elec-02)

**Flow chart.**

```mermaid
flowchart TD
  N1(["The member selects the display on the board"])
  N2["The member clicks Place from case; the case's openings light up"]
  N3["The member clicks the screen window; the display is centred on it and its…"]
  N4{"the part's position should decide instead?"}
  N5["The member does the same for the buttons and the stick"]
  N6(["The parts are positioned from the case and follow it when it changes"]):::done
  N7(["the member clicks the arrow; the chip reads Part → Case and the opening…"]):::done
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

### FL-ELEC-10 Build the board at the bench { #fl-elec-10 }

Use case [UC-ELEC-10](#uc-elec-10) · screens [SCR-ELEC-08](#scr-elec-08)

**Flow chart.**

```mermaid
flowchart TD
  N1(["The member clicks Build sheet"])
  N2["The member checks the top view and the mirrored underside in SCR-ELEC-08"]
  N3{"connections are still open?"}
  N4["The member checks that the listed jumper lengths are in stock"]
  N5["The member clicks Print at 1:1, and measures the 50 mm line on the paper"]
  N6{"the line is not 50 mm?"}
  N7["The member lays the board on the paper and solders in the printed order: J1…"]
  N8(["A soldered board"]):::done
  N9(["the sheet says how many"]):::done
  N10(["the printer scaled the page; the member prints again at 100%"]):::done
  N1 --> N2
  N2 --> N3
  N3 -- "yes" --> N9
  N3 -- "no" --> N4
  N4 --> N5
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

## Screens

### DLG-ELEC-01 Add board { #dlg-elec-01 }

**Kind:** — · **Use cases:** [UC-ELEC-02](#uc-elec-02), [UC-ELEC-03](#uc-elec-03) · **Status:** draft

**Purpose.** This dialog offers every way to get a board into the project: draw it, link it from KiCad, plan it on a proto board, describe a board that already exists, or start from a finished game controller.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/elec"
@Screen(title: "Add board", id: "DLG-ELEC-01", device: .fit, chrome: "none")

VStack(alignment: .leading, spacing: 18) {
  Framed(title: "Add board", width: 1030) {
    VBoxLayout(spacing: 12) {
      HStack(spacing: 8) {
        HStack(alignment: .top, spacing: 10) {
          RouteCard(picture: "DLG-ELEC-01/draw.svg", name: "Draw a board here", line: "Mill it in the space")
          RouteCard(picture: "DLG-ELEC-01/kicad.svg", name: "Link a KiCad file", line: "Made by a fab house")
          RouteCard(picture: "DLG-ELEC-01/proto.svg", name: "Proto board", line: "Plan and test on a breadboard or perfboard", selected: true)
          RouteCard(picture: "DLG-ELEC-01/reference.svg", name: "Reference board", line: "Type the size of a board you have")
          RouteCard(picture: "DLG-ELEC-01/controller.svg", name: "Game controller", line: "Buttons, stick and Pi, already connected")
        }
        .id("E1")
        Callout(1)
      }
      Separator()
      HStack(spacing: 8) { Label("Proto board").bold(); Callout(4) }
      LazyVGrid(columns: [GridItem(.flexible()), GridItem(.flexible())], spacing: 10) {
        HStack(spacing: 6) {
          TypeRow(picture: "DLG-ELEC-01/breadboard.svg", name: "Breadboard", line: "5-hole rows, power rails")
        }
        TypeRow(picture: "DLG-ELEC-01/perfboard.svg", name: "Perfboard", line: "Every pad is separate", selected: true)
        TypeRow(picture: "DLG-ELEC-01/stripboard.svg", name: "Stripboard", line: "Copper strips")
        TypeRow(picture: "DLG-ELEC-01/bus.svg", name: "Bus-pattern board", line: "Rows and rails, soldered")
      }
      .frame(width: 966).id("E4")
      HBoxLayout(spacing: 8) {
        HBoxLayout(spacing: 8) { Label("Columns:"); SpinBox(value: 24).frame(width: 70); Label("Rows:"); SpinBox(value: 18).frame(width: 70) }.id("E5")
        Callout(5)
        Spacer()
      }
      HBoxLayout(spacing: 8) { Label("You place the parts next.").foregroundStyle(.secondary); Spacer(); PushButton("Cancel"); PushButton("Add board", default: true).id("E7"); Callout(7) }
    }
    .padding(16)
  }
  HStack(alignment: .top, spacing: 14) {
    OtherState(when: "Draw a board here is picked", width: 236) {
      HBoxLayout(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("Continue", default: true).id("E2"); Callout(2) }
    }
    OtherState(when: "Link a KiCad file is picked", width: 310) {
      HBoxLayout(spacing: 6) { Label("Pick a .kicad_pcb, .step or .stp file"); Spacer(); PushButton("Browse…"); Callout(3) }.id("E3")
    }
    OtherState(when: "Breadboard is picked", width: 230) {
      HBoxLayout(spacing: 6) { PushButton("Full"); PushButton("Half", default: true); PushButton("Mini") }
    }
  }
  HStack(alignment: .top, spacing: 14) {
    OtherState(when: "The file is from another KiCad version", width: 440) {
      HBoxLayout(spacing: 8) {
        VBoxLayout(spacing: 4) {
          Text("This file was saved by KiCad 7. HackCAD reads KiCad 9 and 10.")
          Text("In KiCad, choose File ▸ Export ▸ STEP and link that file.")
        }
        PushButton("Choose another file")
      }
    }
    OtherState(when: "The file is damaged", width: 440) {
      HBoxLayout(spacing: 8) {
        VBoxLayout(spacing: 4) {
          Text("HackCAD couldn't read a board in this file.")
          Text("Line 412: the file ends here, but the bracket opened in line 1 is not closed. It was not saved completely.")
        }
        PushButton("Choose another file")
      }
    }
  }
  OtherState(when: "Reference board is picked", width: 340) {
    HBoxLayout(spacing: 8) { HBoxLayout(spacing: 8) { PushButton("Type measurements"); PushButton("Board from photo") }.id("E6"); Callout(6); Spacer() }
  }
}
.padding(6)
```

**States.**

- state start: nothing picked → Continue is disabled and the line beside it reads "Pick how you want to make the board."
- state size not valid: a size outside 1 to 100 holes → the field is outlined in red with "Use 1 to 100 holes."
- state file not supported: the file is from another KiCad version → "This file was saved by KiCad 7. HackCAD reads KiCad 9 and 10. In KiCad, choose File ▸ Export ▸ STEP and link that file." with Choose another file (the numbers come from the file and the app)
- state file not readable: the file is damaged or is not a board → "HackCAD couldn't read a board in this file." with the first problem found and its line, and Choose another file; nothing is added to the project

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Route cards | fixed list: "Draw a board here", "Link a KiCad file", "Proto board", "Reference board", "Game controller" | pick one; each card has a picture and one line: "Mill it in the space", "Made by a fab house", "Plan and test on a breadboard or perfboard", "Type the size of a board you have", "Buttons, stick and Pi, already connected" |
| Continue | — | enabled once a card is picked; for the card of drawing it closes the dialog and opens the Board view on a millimetre grid with the outline tool active; for the game controller it reads "Add board"; with Proto board picked the same button is E7 |
| File picker | `.kicad_pcb`, `.step`, `.stp` | shown under the cards once the card for KiCad is picked: the line "Pick a .kicad_pcb, .step or .stp file" and Browse…; Continue and a double click on the card open the same file window; the file is read at once in the background, while the line names the file, and the board is linked when it is read; Cancel stops the reading |
| Proto board types | "Breadboard" ("Full", "Half", "Mini"), "Perfboard", "Stripboard", "Bus-pattern board" | shown under the cards once Proto board is picked; each type shows a thumbnail of its holes and the line "5-hole rows, power rails", "Every pad is separate", "Copper strips", or "Rows and rails, soldered"; the three sizes are buttons on the row of the breadboard that say how many columns and holes they have, and one click on a size picks the breadboard too |
| Size fields | "Columns" and "Rows" in holes | both shown for Perfboard and Stripboard, Columns alone for Bus-pattern board, which has ten rows and its rails as made; defaults 24 × 18 |
| Reference board routes | — | there is nothing to choose here: Continue opens DLG-ELEC-07, where the measurements are typed or taken from a photo (DLG-ELEC-07.E9) |
| Add board | — | takes the place of Continue while Proto board is picked and creates the proto board; the button is disabled until a type and a valid size are chosen, and the line beside it says which is missing |

</div>

**Entry and exit.**

- entry: Board in the Electronics toolbar, or "Board" in command search; also Place part, a part of the library, Route and Design check while the project has no board, with a line that says why
- exit: drawing opens SCR-ELEC-02; the game controller opens it with its parts and traces in place, all of them the member's own to change; a linked file opens SCR-ELEC-02 with the panel of SCR-ELEC-04
- exit: a proto board opens SCR-ELEC-01; Netlist and "Breadboard layout" ("Perfboard", "Stripboard" and "Bus-pattern board" for the others, with a number when there are several) appear in the model tree
- exit: a reference board opens DLG-ELEC-07
- Esc or Cancel closes the dialog and changes nothing

### DLG-ELEC-02 Promote { #dlg-elec-02 }

**Kind:** — · **Use cases:** [UC-ELEC-04](#uc-elec-04) · **Status:** draft

**Purpose.** One dialog asks the few things HackCAD needs to turn a breadboard into a board. The defaults suit a small single-sided board milled in the space.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/elec"
@Screen(title: "Promote", id: "DLG-ELEC-02", device: .fit, chrome: "none")

VStack(alignment: .leading, spacing: 18) {
  Framed(title: "Promote to a milled board", width: 560) {
    VBoxLayout(spacing: 12) {
      FormLayout {
        FormRow("Board size:") { ComboBox(items: ["Fit to parts", "70 × 50 mm", "100 × 70 mm"], currentText: "Fit to parts").state(.focused).id("E1"); Callout(1) }
        FormRow("Copper sides:") { HBoxLayout(spacing: 12) { RadioButton("Single-sided", checked: true); RadioButton("Double-sided") }.id("E2"); Callout(2) }
        FormRow("Machine and bit:") {
          VBoxLayout(spacing: 5) {
            ComboBox(items: ["Shapeoko 3 XL"], currentText: "Shapeoko 3 XL")
            ComboBox(items: ["30° V-bit, 0.1 mm tip"], currentText: "30° V-bit, 0.1 mm tip")
            Text("Traces 0.6 mm, gaps 0.4 mm").foregroundStyle(.secondary)
          }
          .id("E3")
          Callout(3)
        }
        FormRow("Parts side:") { VBoxLayout(spacing: 6) { RadioButton("Bare side (solder on the copper side)", checked: true); RadioButton("Copper side") }.id("E4"); Callout(4) }
        FormRow("Priority:") { HBoxLayout(spacing: 12) { RadioButton("Fewest jumpers", checked: true); RadioButton("Smallest board") }.id("E5"); Callout(5) }
        FormRow("Rail names:") {
          VBoxLayout(spacing: 5) {
            HBoxLayout(spacing: 6) { Label("bottom + rail").frame(width: 100); ComboBox(items: ["5V", "3V3", "GND"], currentText: "5V", editable: true) }
            HBoxLayout(spacing: 6) { Label("bottom − rail").frame(width: 100); ComboBox(items: ["5V", "3V3", "GND"], currentText: "GND", editable: true) }
          }
          .id("E6")
          Callout(6)
        }
      }
      VStack(alignment: .leading, spacing: 6) {
        Text("ⓘ  2 parts are not on the breadboard: C1, C2. They will be added beside the others.")
        Text("ⓘ  3 connections are not wired yet. The board will include them.")
      }
      .padding(9).frame(maxWidth: .infinity, alignment: .leading).border(.separator).cornerRadius(4)
      HBoxLayout(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("Promote", default: true).id("E7"); Callout(7) }
    }
    .padding(16).frame(maxWidth: .infinity)
  }
  OtherState(when: "Promote to a perfboard: this replaces Board size to Priority", width: 560) {
    FormLayout {
      FormRow("Perfboard size:") { HBoxLayout(spacing: 8) { ComboBox(items: ["Fit to parts", "Columns × rows"], currentText: "Fit to parts"); SpinBox(value: 24).disabled(); Label("×"); SpinBox(value: 18).disabled() }.id("E8"); Callout(8) }
    }
  }
}
.padding(6)
```

**States.**

- state does not fit: the parts cannot fit the blank → "These parts need at least 62 × 41 mm. Pick a larger blank." under E1; for a perfboard in holes, under E8
- state unplaced parts: some netlist parts are not on the breadboard → "2 parts are not on the breadboard: C1, C2. They will be added beside the others."; parts that no board takes are named in a line of their own
- state unmade connections: the breadboard is not finished → "3 connections are not wired yet. The board will include them."

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Board size | "Fit to parts" and the stock blanks (70 × 50 mm, 100 × 70 mm, and the space's own) | Fit to parts is the default; the blanks are sorted by size |
| Copper sides | "Single-sided", "Double-sided" | Single-sided is the default |
| Machine and bit | the CNCs of the space and its V-bits with a known tip width | the machine that is marked for circuit boards is the default, and the finest bit, or a 30° V-bit with a tip of 0.1 mm when the space has none; below it, the resulting rules: "Traces 0.6 mm, gaps 0.4 mm", and a warning when the board is larger than the travel of the machine |
| Parts side | "Bare side (solder on the copper side)", "Copper side" | the bare side is the default; not shown for a double-sided board |
| Priority | "Fewest jumpers", "Smallest board" | Fewest jumpers is the default; Smallest board counts only with Fit to parts |
| Rail names | one row per rail in use whose net is not clear | "5V", "3V3", "GND" or a typed name; shown only when there is such a rail, with what is on it; a row stays after it was named |
| Promote | — | creates the board and opens it; disabled while a field is not valid; a refusal is shown in the dialog, which stays open |
| Perfboard size | "Fit to parts" or "Columns × rows" with two numbers | replaces E1 to E5 when Perfboard was chosen; Fit to parts is the default |

</div>

**Entry and exit.**

- entry: Promote ▸ Milled board or Promote ▸ Perfboard in SCR-ELEC-01
- exit: the new board opens in SCR-ELEC-02 (or SCR-ELEC-01 for a perfboard) with its chip (CNC) in the tree; its result card follows with auto layout (#131)
- Esc or Cancel closes the dialog and changes nothing

### DLG-ELEC-03 Enclosure from board { #dlg-elec-03 }

**Kind:** — · **Use cases:** [UC-ELEC-01](#uc-elec-01) · **Status:** draft

**Purpose.** This dialog wraps a printable case around a board or a plate of modules. The values come from the printer profile and can be changed.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/elec"
@Screen(title: "mill-stand — HackCAD", id: "DLG-ELEC-03", device: .wide)

AppWindow(type: "Woodworking", units: "in · 1/32 · stock: 3/4 in birch plywood", selected: "Controller board selected", hint: "Openings and vents are suggested from the board's parts") tools: {
  ToolSets()
  Separator()
  ToolButton("Place module"); ToolButton("Mounting plate"); ToolButton("Wiring"); ToolButton("Pin map"); ToolButton("Enclosure", checked: true); ToolButton("Design check")
} left: {
  Label("Model tree")
  TreeWidget {
    TreeWidgetItem("Cabinet") { ProcessChip(process: "cut") }
    TreeWidgetItem("Pod") { ProcessChip(process: "cut") }
    TreeWidgetItem("Controller board") { Chip2(text: "Reference", color: .gray, width: 82) }.selected()
  }
  .frame(maxHeight: .infinity)
  Label("Library")
  ListWidget { ListWidgetItem("Lumber"); ListWidgetItem("Hardware"); ListWidgetItem("Electronics") }
} viewport: {
  BoardPicture(picture: "DLG-ELEC-03/enclosure.svg", height: 682, face: "shared/cube-iso.svg").id("E10")
} right: {
  VBoxLayout(spacing: 7) {
    Label("Enclosure").bold()
    HBoxLayout(spacing: 6) { Label("Board:"); ComboBox(items: ["Controller board"], currentText: "Controller board").id("E1"); Callout(1) }
    HBoxLayout(spacing: 6) { Label("Wall:"); LineEdit("2 mm").id("E2"); Callout(2) }
    HBoxLayout(spacing: 6) { Label("Clearance:"); LineEdit("1 mm").id("E3"); Callout(3) }
    Separator()
    HBoxLayout(spacing: 6) { Label("Standoffs").bold(); Callout(4) }
    VBoxLayout(spacing: 6) {
      ComboBox(items: ["Screw into plastic", "Heat-set insert"], currentText: "Heat-set insert")
      HBoxLayout(spacing: 6) { Label("Screw:"); ComboBox(items: ["Largest that fits", "M2.5", "M3"], currentText: "Largest that fits") }
      HBoxLayout(spacing: 6) { Label("Height:"); LineEdit("5 mm") }
    }
    .id("E4")
    Separator()
    HBoxLayout(spacing: 6) { Label("Lid:"); ComboBox(items: ["Snap fit", "Screws"], currentText: "Snap fit").id("E5"); Callout(5) }
    HBoxLayout(spacing: 6) { Label("Fan:"); ComboBox(items: ["None", "30 mm", "40 mm"], currentText: "40 mm").id("E6"); Callout(6) }
    Separator()
    HBoxLayout(spacing: 6) { Label("Openings").bold(); Callout(7) }
    VBoxLayout(spacing: 7) {
      CheckBox("USB · 10 mm × 5.2 mm", checked: true)
      CheckBox("Power · 11 mm × 13 mm", checked: true)
      CheckBox("microSD · 14 mm × 3.8 mm", checked: true)
    }
    .id("E7")
    HBoxLayout(spacing: 6) { Label("      "); CheckBox("Finger notch · microSD", checked: true).id("E8"); Callout(8); Spacer() }
    Separator()
    HBoxLayout(spacing: 6) { Label("Vents").bold(); Callout(9) }
    VBoxLayout(spacing: 6) { CheckBox("Over parts that get warm", checked: true); Label("Motor driver (3)") }.id("E9")
    HBoxLayout(spacing: 6) { VBoxLayout(spacing: 6) { Label("Outside 106 mm × 76 mm × 27.6 mm,"); Label("inside 23.6 mm high."); Label("The case fits the sizes that HackCAD"); Label("has for the board. Measure your own"); Label("board and plugs before you print.") }.id("E11"); Callout(11) }
    Spacer()
    OkCancel()
  }
  .padding(6).frame(maxHeight: .infinity)
} history: {
  Step(label: "Labels"); Step(label: "Wiring"); Step(label: "Board (ref)"); Step(label: "Enclosure · preview", state: "active")
  RollbackBar()
}
```

**States.**

- state nothing picked: OK is disabled, and the hint bar reads "Click a board or a mounting plate."
- state no holes: the board has no mounting holes → "This board has no mounting holes. It will rest on corner supports." and "They carry it, and nothing holds it down."
- state wall too thin: less than the printer can print → "Your printer needs at least 0.8 mm." (the value is the profile's)
- state port inside: a port does not reach a wall → its row reads "USB-C is 6 mm from the wall" and is unticked

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Board | the board drawn in the project, module, reference board or mounting plate picked | "Pick a board or a mounting plate" |
| Wall | checked against the printer profile | 2 mm by default |
| Clearance | between board edge and wall | 1 mm for a board, 0 mm for a mounting plate |
| Standoffs | "Heat-set insert", "Screw into plastic", the screw size, and the height | inserts and "Largest that fits" by default; height 5 mm, and more when parts below the board need it; the screws used are named |
| Lid | "Snap fit", "Screws" | the snap fit uses the printer's fit |
| Fan | "None", "30 mm", "40 mm" on the lid | adds the grille and four screw holes; a fan the lid is too small for is refused |
| Openings | one row per port, with the size of its opening | ticked by default when the port meets a wall; a row can be unticked; the openings show in the preview; a port that reaches into the wall, or whose height is not known, says so |
| Finger notch | a row under the opening of a card socket | off until ticked |
| Vents | "Over parts that get warm", with the parts named below | ticked by default; not offered when no part is marked as warm |
| Preview | base and lid | the lid is lifted so the inside can be seen |
| The case | outside and inside size, and what is not checked | the text says that the case fits the sizes HackCAD has for the board and that the member measures the board and the plugs; parts whose height is not known are named |

</div>

**Entry and exit.**

- entry: Enclosure in the toolbar, or right-click a board ▸ Enclosure from board
- exit: OK adds "Enclosure base" and "Enclosure lid" with the print chip; the lid's own step opens the same settings
- a sketch on a wall adds an opening of the member's own

### DLG-ELEC-04 Control openings { #dlg-elec-04 }

**Kind:** — · **Use cases:** [UC-ELEC-01](#uc-elec-01) · **Status:** draft

**Purpose.**

This dialog cuts an opening for every button and stick on a board, for every port that meets the picked shell, or a window for the picture of every display. A live section shows how the switch, the cap and the opening stack up.

A wrong opening is found out after hours of printing, so the dialog says what it has checked and what it has not. The rows for ports (E9) take the place of the controls, the cap, the clearance and the section; they look as in the enclosure dialog (DLG-ELEC-03). For displays only the list, the clearance and the chamfer are there, because a window has no cap. It lies around the middle of the picture, which on many displays is not the middle of the glass.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/elec"
@Screen(title: "pocket-arcade — HackCAD", id: "DLG-ELEC-04", device: .wide)

AppWindow(type: "Electronics", units: "mm · 0.01", selected: "Front shell selected", hint: "Untick any control you do not want an opening for") tools: {
  ToolSets(selected: "Model")
  Separator()
  ToolButton("Board"); ToolButton("Place part"); ToolButton("Mounting plate"); ToolButton("Route"); ToolButton("Enclosure"); ToolButton("Cutout", checked: true); ToolButton("Design check")
} left: {
  Label("Model tree")
  TreeWidget {
    TreeWidgetItem("Controller board", hasChildren: true) { ProcessChip(process: "CNC") }
    TreeWidgetItem("Front shell") { ProcessChip(process: "print", on: true) }.selected()
    TreeWidgetItem("Back shell") { ProcessChip(process: "print") }
    TreeWidgetItem("Display 5 in") { ProcessChip(process: "bought") }
  }
  .frame(maxHeight: .infinity)
  Label("Library")
  ListWidget { ListWidgetItem("Boards"); ListWidgetItem("Controls"); ListWidgetItem("Power") }
} viewport: {
  BoardPicture(picture: "DLG-ELEC-04/openings.svg", height: 682, face: "shared/cube-iso.svg").id("E6")
} right: {
  VBoxLayout(spacing: 7) {
    Label("Cutout").bold()
    HBoxLayout(spacing: 6) { Label("Openings for").bold(); Callout(7) }
    VBoxLayout(spacing: 5) {
      ComboBox(items: ["From board", "Ports", "Displays"], currentText: "From board")
      ComboBox(items: ["Controller board"], currentText: "Controller board")
      HBoxLayout(spacing: 6) { Label("Shell"); Label("Front shell"); Spacer() }
    }
    .id("E7")
    Separator()
    HBoxLayout(spacing: 6) { Label("Controls of the board").bold(); Callout(1) }
    VBoxLayout(spacing: 4) {
      CheckBox("D-pad · opening 26.4 mm", checked: true)
      CheckBox("A · opening 8.4 mm", checked: true)
      CheckBox("B · opening 8.4 mm", checked: true)
      CheckBox("X · opening 8.4 mm", checked: true)
      CheckBox("Analog stick · Type the cap size.", checked: true)
      CheckBox("One cap for the whole D-pad", checked: true)
    }
    .id("E1")
    Separator()
    HBoxLayout(spacing: 6) { Label("Cap").bold(); Callout(8) }
    VBoxLayout(spacing: 5) {
      HBoxLayout(spacing: 6) { Label("Cap").frame(width: 130); ComboBox(items: ["Round", "Cross", "Stick"], currentText: "Round") }
      HBoxLayout(spacing: 6) { Label("Size").frame(width: 130); LineEdit("8 mm") }
      HBoxLayout(spacing: 6) { Label("Height").frame(width: 130); LineEdit("7 mm") }
    }
    .id("E8")
    Separator()
    HBoxLayout(spacing: 6) { Label("Clearance: cap size +").frame(width: 130); LineEdit("0.4 mm").state(.focused).id("E2"); Callout(2) }
    HBoxLayout(spacing: 6) { Label("Chamfer:").frame(width: 130); LineEdit("0.6 mm").id("E3"); Callout(3) }
    Separator()
    HBoxLayout(spacing: 6) { Label("Stack-up · A").bold(); Callout(4) }
    VStack(alignment: .leading, spacing: 5) {
      Image("DLG-ELEC-04/section.svg").resizable().frame(width: 190, height: 131)
      Text("Switch 5.75 mm · cap 8 mm · opening 8.4 mm").font(.caption)
      Text("Cap stands 1.15 mm above the case")
    }
    .id("E4")
    Separator()
    HBoxLayout(spacing: 6) { Label("For displays:"); PushButton("Measure my display").id("E11"); Callout(11); Spacer() }
    HBoxLayout(spacing: 6) { Label("Stick travel:"); Text("✓ Full travel").foregroundStyle(.green).id("E5"); Callout(5); Spacer() }
    HBoxLayout(spacing: 6) { VBoxLayout(spacing: 3) { Label("Print one opening first.") }.id("E10"); Callout(10); Spacer() }
    Spacer()
    OkCancel()
  }
  .padding(6).frame(maxHeight: .infinity)
} history: {
  Step(label: "Board"); Step(label: "Front shell"); Step(label: "Back shell"); Step(label: "Cutout 1 · preview", state: "active")
  RollbackBar()
}
```

**States.**

- state no cap size: nothing typed for a control yet → its row ends in "Type the cap size." and it gets no opening
- state cap below the surface: → amber "The cap is 0.3 mm below the case. Use a taller cap or a thinner shell."
- state openings touch: less than 0.8 mm of wall between two openings → both rows are amber with the distance
- state height not typed: the opening is made, and the section asks for the height of the cap
- state no board: the project has no board with controls, ports or a display → the hint bar says what to place first, and OK is disabled
- state not under the shell, or an opening that reaches over an edge or into another hole: the row says so in amber
- state no display: for displays, when the picked board has none or none is there → "The library knows no display here. Measure yours: it takes seven readings." above E11

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Controls of the board | the buttons, switches and sticks on the board, or its displays | a list with a tick for each opening, in the order of the parts; "One cap for the whole D-pad" makes one row of the four; the row of a display says the size of its window, such as "window 108 mm × 64.8 mm" |
| Clearance | "Clearance: cap size +" | a value field, 0.4 mm by default, over the full width of the cap; changes the preview and the section at once; for displays it reads "Clearance: picture +" and is 0 mm by default |
| Chamfer | "Chamfer:" | a value field, 0.6 mm by default; 0 for none |
| Stack-up section | the control picked in E1 | switch, cap and opening in section, with their sizes, and how far the cap stands above the case |
| Stick travel | the stick's opening | "✓ Full travel" in green, or the angle at which it touches |
| Preview | all openings on the shell | dashed |
| Openings for | "From board" for its controls, "Ports" for its ports, "Displays" for the pictures of its displays; the board, and the part that the openings go into | one board alone is picked already |
| Cap | "Round", "Cross" or "Stick", and the sizes of the cap picked in E1 | the library has no caps, so the member types them; "Use this size for all round caps without one" fills the others; neck, cap thickness, pivot height and full tilt for a stick only |
| Openings | for ports: one row per port with the size of its opening, and a row for the finger notch under a card socket | as in the enclosure dialog |
| What is checked | a text | what was checked against the shell, and what the member has to measure or try |
| Measure my display | a button under the list of displays, only for displays | opens DLG-ELEC-08; the display is in the project afterwards and can be picked as the board |

</div>

**Entry and exit.**

- entry: Cutout in the toolbar, then a click on the board and on the shell
- exit: OK adds one Cutout feature that follows the controls, ports or displays; its step opens the same settings

### DLG-ELEC-05 Export config { #dlg-elec-05 }

**Kind:** — · **Use cases:** [UC-ELEC-06](#uc-elec-06) · **Status:** draft

**Purpose.** This dialog writes the machine's own numbers as settings for its firmware.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/elec"
@Screen(title: "Export config", id: "DLG-ELEC-05", device: .fit, chrome: "none")

struct CfgLine: View {
  var key: String
  var value: String = ""
  var model: Bool = false
  var body: some View {
    HStack(spacing: 6) {
      Text(key).font(.system(size: 11, design: .monospaced))
      if value != "" {
        if model { Text(value).font(.system(size: 11, design: .monospaced)).bold().foregroundStyle(.blue).underline() } else { Text(value).font(.system(size: 11, design: .monospaced)) }
      }
      Spacer()
    }
  }
}

VStack(alignment: .leading, spacing: 18) {
  Framed(title: "Export config", width: 880) {
    VBoxLayout(spacing: 12) {
      HBoxLayout(spacing: 8) { Label("Firmware:"); HBoxLayout(spacing: 12) { RadioButton("FluidNC", checked: true); RadioButton("Marlin"); RadioButton("Custom script") }.id("E1"); Callout(1); Spacer() }
      HBoxLayout(spacing: 8) { Label("Axes").bold(); Callout(2); Spacer() }
      TableView(columns: ["Axis", "Steps", "From", "Travel limits", "From", "Pins", "From"], rows: [
        ["Slide", "80 per mm", "belt 20T, 1/16 steps", "0 to 500 mm", "parameter travel", "26, 25", "pin map"],
        ["Pan", "26.67 per °", "gear 3:1, 1/16 steps", "−45° to 45°", "joint limits", "27, 14", "pin map"]
      ], rowHeaders: false).id("E2")
      HBoxLayout(spacing: 8) { Label("Preview · config.yaml").bold(); Callout(4); Spacer(); Text("Highlighted").bold().foregroundStyle(.blue).underline(); Text("= from the model").foregroundStyle(.secondary) }
      ScrollView {
        VStack(alignment: .leading, spacing: 3) {
          CfgLine(key: "name:", value: "camera-slider", model: true)
          CfgLine(key: "axes:")
          CfgLine(key: "  x:")
          CfgLine(key: "    steps_per_mm:", value: "80.000", model: true)
          CfgLine(key: "    max_travel_mm:", value: "500.000", model: true)
          CfgLine(key: "    motor0:")
          CfgLine(key: "      limit_neg_pin:", value: "gpio.34", model: true)
          CfgLine(key: "      step_pin:", value: "gpio.26", model: true)
          CfgLine(key: "      direction_pin:", value: "gpio.25", model: true)
          CfgLine(key: "  a:")
          CfgLine(key: "    steps_per_mm:", value: "26.667", model: true)
          CfgLine(key: "    max_travel_mm:", value: "90.000", model: true)
          CfgLine(key: "    motor0:")
          CfgLine(key: "      step_pin:", value: "gpio.27", model: true)
          CfgLine(key: "      direction_pin:", value: "gpio.14", model: true)
        }
        .padding(10)
      }
      .frame(height: 290).background(.surface).border(.separator).id("E4")
      HBoxLayout(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("Save", default: true).id("E5"); Callout(5) }
    }
    .padding(16).frame(maxWidth: .infinity)
  }
  OtherState(when: "When Custom script is picked", width: 520) {
    HBoxLayout(spacing: 8) { Label("Script template:"); HBoxLayout(spacing: 6) { LineEdit("slider-moves.tmpl"); PushButton("Browse…") }.id("E3"); Callout(3) }
  }
}
.padding(6)
```

**States.**

- state missing value: → the row reads "No motor on the pan axis" and Save is disabled
- state unknown name in the template: → "Line 12: {pan_speed} is not a value HackCAD knows." with the list of names

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Firmware | "FluidNC", "Marlin", "Custom script" | remembered for the project |
| Axes | one row per driven joint | steps per mm or per degree, travel limits and pins, each with where it comes from ("belt 20T, 1/16 steps") |
| Script template | a `.txt` or `.tmpl` file | shown for Custom script |
| Preview | the file as it will be written | scrolls; values from the model are highlighted |
| Save | — | `config.yaml`, `Configuration.h` or the template's name |

</div>

**Entry and exit.**

- entry: Export config in the Assembly tab or the Electronics tools
- exit: the file is saved, and the hint bar shows its name with Show in folder

### DLG-ELEC-06 Mounting plate { #dlg-elec-06 }

**Kind:** — · **Use cases:** [UC-ELEC-07](#uc-elec-07) · **Status:** draft

**Purpose.** This dialog gathers ready-made modules on a printed plate with a standoff under every mounting hole. The same standoffs can be added to a body when one module is dropped onto it.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/elec"
@Screen(title: "camera-slider — HackCAD", id: "DLG-ELEC-06", device: .fit, chrome: "none")

WindowAndStates(title: "camera-slider — HackCAD") window: {
AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", units: "mm · 0.01", selected: "16 standoffs", hint: "Drag modules on the plate · they push apart to keep 2 mm clear") tools: {
  HBoxLayout(spacing: 0) { ToolButton("Model"); ToolButton("Motion"); ToolButton("Electronics", checked: true) }
  Separator()
  ToolButton("Place module"); ToolButton("Mounting plate", checked: true); ToolButton("Wiring"); ToolButton("Cable chain"); ToolButton("Enclosure"); ToolButton("Pin map"); ToolButton("Design check")
} left: {
  Label("Model tree")
  TreeWidget {
    TreeWidgetItem("ESP32 DevKit") { ProcessChip(process: "bought") }
    TreeWidgetItem("TMC2209 × 2") { ProcessChip(process: "bought") }
    TreeWidgetItem("Buck 12 V to 5 V") { ProcessChip(process: "bought") }
    TreeWidgetItem("Mounting plate") { ProcessChip(process: "print", on: true) }.selected()
  }
  .frame(maxHeight: .infinity)
  Label("Library · Electronics")
  ListWidget { ListWidgetItem("ESP32 DevKit"); ListWidgetItem("TMC2209 driver"); ListWidgetItem("DC barrel jack"); ListWidgetItem("Buck 12 V to 5 V") }
} viewport: {
  BoardPicture(picture: "DLG-ELEC-06/plate.svg", height: 648).frame(height: 682).id("E5")
} right: {
  VBoxLayout(spacing: 9) {
    Label("Mounting plate").bold()
    HBoxLayout(spacing: 6) { Label("Modules"); Callout(1) }
    VBoxLayout(spacing: 5) { CheckBox("Relay module · 4 holes", checked: true); CheckBox("FluidNC controller · 4 holes", checked: true); CheckBox("L298N driver · 4 holes", checked: true); CheckBox("DM542T driver · 4 holes", checked: true); CheckBox("TMC2209 driver · No holes: corner supports") }.id("E1")
    Separator()
    HBoxLayout(spacing: 6) { Label("Plate"); Callout(2) }
    VBoxLayout(spacing: 6) {
      ComboBox(items: ["Fit to modules", "Type the size"], currentText: "Fit to modules")
      HBoxLayout(spacing: 6) { Label("Thickness:"); LineEdit("3 mm") }
    }
    .id("E2")
    Separator()
    HBoxLayout(spacing: 6) { Label("Standoffs"); Callout(3) }
    VBoxLayout(spacing: 6) {
      ComboBox(items: ["Heat-set insert", "Screw into plastic"], currentText: "Heat-set insert")
      HBoxLayout(spacing: 6) { Label("Height:"); LineEdit("5 mm") }
      Text("16 standoffs · M2.5 heat-set inserts").foregroundStyle(.secondary)
    }
    .id("E3")
    Separator()
    HBoxLayout(spacing: 6) { Label("Spacing:"); LineEdit("2 mm").id("E4"); Callout(4) }
    Spacer()
    OkCancel()
  }
  .padding(6).frame(maxHeight: .infinity)
} history: {
  Step(label: "Gear link"); Step(label: "Modules"); Step(label: "Mounting plate · preview", state: "active")
  RollbackBar()
}
} states: {
  OtherState(when: "In the insert panel of the library, when a module is dropped on a body", width: 330) {
    Label("Insert as").bold()
    HBoxLayout(spacing: 8) {
      VBoxLayout(spacing: 7) { RadioButton("Part"); RadioButton("Part + standoffs", checked: true); RadioButton("Reference") }.id("E6")
      Callout(6); Spacer()
    }
    OkCancel()
  }
}
```

**States.**

- state no modules: → OK is disabled, and the panel and the hint bar read "Drag modules from the Electronics shelf first."
- state module without holes: → its row reads "No holes: corner supports"
- state typed plate too small: → "The modules need at least 74 × 66 mm.", with the size in the units of the project; OK is disabled

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Modules | the modules on the surface that stand on nothing else yet, all ticked | a list with their hole counts; a module without a tick is left off the plate |
| Plate | size and thickness | "Fit to modules" by default, or "Type the size" with a length and a width; 3 mm thick |
| Standoffs | "Heat-set insert", "Screw into plastic", and height, 5 mm to start | the number of standoffs with the thread, such as "16 standoffs · M2.5 heat-set inserts" |
| Spacing | smallest distance between modules | 2 mm |
| Preview | plate, standoffs and modules | modules that were moved show a ghost at the old place, with a line to the new one |
| Insert as | "Part", "Part + standoffs", "Reference" | in the insert panel of the library, not here, when a module is dropped on a flat face of a body |

</div>

**Entry and exit.**

- entry: Mounting plate in the Electronics tools, or a module dropped on a face
- exit: OK adds "Mounting plate" with the print chip; the standoffs follow when a module is moved. Modules that are moved too close afterwards are pushed apart the next time the plate is edited

### DLG-ELEC-07 Reference board { #dlg-elec-07 }

**Kind:** — · **Use cases:** [UC-ELEC-07](#uc-elec-07) · **Status:** draft

**Purpose.** This dialog describes a board that is not in the library, by typing its measurements. A button fills them in from a phone photo that was taken over a ruler: it opens a window of its own, because tracing needs room. The ruler gives the scale while tracing, and the true length of the board, typed at the end, gives the sizes. HackCAD finds no outlines by itself.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/elec"
@Screen(title: "mill-stand — HackCAD", id: "DLG-ELEC-07", device: .fit, chrome: "none")

WindowAndStates(title: "mill-stand — HackCAD") window: {
AppWindow(type: "Woodworking", units: "in · 1/32 · stock: 3/4 in birch plywood", selected: "USB port selected", hint: "Click a board edge to add a port") tools: {
  ToolSets()
  Separator()
  ToolButton("Board", checked: true); ToolButton("Place module"); ToolButton("Mounting plate"); ToolButton("Wiring"); ToolButton("Pin map"); ToolButton("Enclosure"); ToolButton("Design check")
} left: {
  Label("Model tree")
  TreeWidget {
    TreeWidgetItem("Cabinet") { ProcessChip(process: "cut") }
    TreeWidgetItem("Pod") { ProcessChip(process: "cut") }
    TreeWidgetItem("Controller board") { Chip2(text: "Reference", color: .gray, width: 82) }.selected()
  }
  .frame(maxHeight: .infinity)
  Label("Library")
  ListWidget { ListWidgetItem("Lumber"); ListWidgetItem("Hardware"); ListWidgetItem("Electronics") }
} viewport: {
  BoardPicture(picture: "DLG-ELEC-07/board.svg", height: 648).frame(height: 682)
} right: {
  VBoxLayout(spacing: 8) {
    Label("Reference board").bold()
    HBoxLayout(spacing: 5) { PushButton("Board from a photo…").id("E9"); Callout(9); Spacer() }
    HBoxLayout(spacing: 6) { Label("Size").bold(); Callout(1) }
    VBoxLayout(spacing: 5) {
      HBoxLayout(spacing: 5) { Label("Length:"); LineEdit("100 mm"); Label("Width:"); LineEdit("70 mm") }
      HBoxLayout(spacing: 5) { Label("Thickness:"); LineEdit("1.6 mm") }
    }
    .id("E1")
    Separator()
    HBoxLayout(spacing: 6) { Label("Mounting holes").bold(); Callout(2) }
    VBoxLayout(spacing: 5) {
      HBoxLayout(spacing: 5) { ComboBox(items: ["None", "4 in a rectangle", "At measured places"], currentText: "4 in a rectangle"); Label("Diameter:"); LineEdit("3.2 mm") }
      HBoxLayout(spacing: 5) { Label("Spacing:"); LineEdit("92 mm"); Label("×"); LineEdit("62 mm") }
    }
    .id("E2")
    Separator()
    HBoxLayout(spacing: 6) { Label("Ports").bold(); Callout(3) }
    TableView(columns: ["Name", "Edge", "At", "Width", "Height", "Above"], rows: [["Power", "Left", "15", "12", "11", "0"], ["USB", "Left", "45", "12", "11", "0"]], selection: [1], rowHeaders: false).id("E3")
    HBoxLayout(spacing: 5) { PushButton("Add port"); PushButton("Remove port") }
    Text("Above = height above the board").font(.caption).foregroundStyle(.secondary)
    Separator()
    HBoxLayout(spacing: 6) { Label("Tallest part").bold(); Callout(4) }
    HBoxLayout(spacing: 5) { Label("Above:"); LineEdit("14 mm"); Label("Below:"); LineEdit("2 mm") }.id("E4")
    Spacer()
    OkCancel()
  }
  .padding(6).frame(maxHeight: .infinity)
} history: {
  Step(label: "Labels"); Step(label: "Wiring"); Step(label: "Board (ref) · preview", state: "active")
  RollbackBar()
}
} states: {
  OtherState(when: "The window Board from a photo", width: 860) {
    HStack(alignment: .top, spacing: 16) {
      VStack(alignment: .leading, spacing: 8) {
        Image("DLG-ELEC-07/photo.svg").resizable().frame(width: 470, height: 270).id("E5")
        HBoxLayout(spacing: 6) { PushButton("Open photo…"); Label("controller.jpg"); Spacer(); PushButton("Zoom out"); PushButton("Zoom in"); PushButton("Whole photo"); Callout(5) }
        Text("Take the photo from straight above, with a ruler beside the board.").font(.caption).foregroundStyle(.secondary)
      }
      .frame(width: 480)
      VBoxLayout(spacing: 9) {
        HBoxLayout(spacing: 6) { PushButton("Ruler line"); Callout(6); Spacer() }
        HBoxLayout(spacing: 6) { Label("Length on the ruler"); LineEdit("100 mm") }.id("E6")
        HBoxLayout(spacing: 6) { HBoxLayout(spacing: 2) { PushButton("Outline", checked: true); PushButton("Hole"); PushButton("Port") }.id("E7"); Callout(7); Spacer() }
        Separator()
        VBoxLayout(spacing: 6) {
          Text("You traced 98.6 mm. Type the real length.")
          HBoxLayout(spacing: 6) { Label("True size"); LineEdit("100 mm").state(.focused); Callout(8) }
        }
        .id("E8")
        Text("The board is 100 mm × 70 mm. 2 holes, 1 port")
        Separator()
        CheckBox("Keep the photo in the project")
        Text("It is stored without the place, the date and the camera, which are in most photos.").font(.caption).foregroundStyle(.secondary)
        HBoxLayout(spacing: 6) { Spacer(); PushButton("Cancel"); PushButton("Use these measurements", default: true) }
      }
      .frame(maxWidth: .infinity)
    }
  }
}
```

**States.**

- state hole off the board: → a sentence names the hole and its place, such as "Hole 1 is outside the board", and OK is disabled
- state no scale yet: → trace tools are disabled with "Mark the ruler first."
- state ruler and true size disagree by more than 3%: → "The photo may be tilted. Check the ruler line." ; the typed size is used
- state photo refused: a damaged or far too large file, or one that is no photo → a sentence says why, and the photo that was open stays; the window can be used while a photo is read

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Size | length, width, thickness | any unit; what was typed is kept ("100 mm" in an inch project) |
| Mounting holes | "None" to start, "4 in a rectangle" with spacing in both directions, or "At measured places" with one row per hole, and the diameter | four holes are centred on the board; they become rows of measured places, where each can be moved |
| Ports | one row per port | added by clicking a board edge or with a button; name, edge, place along the edge, width, height and height above the board |
| Tallest part | above and below the board | used for the space that the board needs; not drawn as a body |
| Photo | `.jpg`, `.png`, and `.heic` on a Mac | the large area of the window Board from a photo; while it is empty: "Take the photo from straight above, with a ruler beside the board."; below it "Open photo…", the name of the file, "Zoom out", "Zoom in" and "Whole photo"; the wheel zooms too, and dragging with another mouse button moves the photo |
| Ruler line | two points on the ruler and the length between them | sets the scale: drag from one mark of the ruler to another, then type "Length on the ruler" |
| Trace tools | "Outline", "Hole", "Port" | drawn over the photo; each mark can be dragged, moved with the arrow keys and removed with Delete; the outline is the four corners of the board, a hole is dragged from its middle to its rim, a port is a box around it |
| True size | the board's measured length | corrects the scale: "You traced 98.6 mm. Type the real length."; everything traced is scaled with it |
| Board from a photo… | a button at the top of the panel | opens the window with E5 to E8; "Use these measurements" fills in the size, the holes and the ports of the panel, where each number can still be changed, and the heights of ports are typed |

</div>

**Entry and exit.**

- entry: Insert part ▸ Reference board, or Add board ▸ Reference board
- exit: OK adds the board with the mode chip Reference
- exit: the photo is not kept in the project unless "Keep the photo in the project" is ticked. "It is stored without the place, the date and the camera, which are in most photos.", and without the name of its file

### DLG-ELEC-08 Measure my display { #dlg-elec-08 }

**Kind:** — · **Use cases:** [UC-ELEC-07](#uc-elec-07) · **Status:** draft

**Purpose.** This guide asks for seven calliper readings, one at a time, and saves the display as a library part whose picture area is known. The picture is what lights up, not the dark frame around it; the hints say so, because mixing the two up moves the window.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/elec"
@Screen(title: "Measure my display", id: "DLG-ELEC-08", device: .fit, chrome: "windows", window: "dialog")

struct Reading: View {
  var label: String
  var value: String
  var body: some View {
    HStack(spacing: 8) { Text("✓").foregroundStyle(.green); Text(label); Spacer(); Text(value).bold() }
  }
}

VBoxLayout(spacing: 12) {
  HStack(alignment: .top, spacing: 16) {
    VStack(alignment: .leading, spacing: 8) {
      Image("DLG-ELEC-08/display.svg").resizable().frame(width: 520, height: 300).id("E1")
      HStack(spacing: 8) { Callout(1); Text("Measurement 7 of 7").foregroundStyle(.secondary); Spacer() }
    }
    .frame(width: 520)
    HStack(alignment: .top, spacing: 8) {
      VStack(alignment: .leading, spacing: 8) {
        Reading(label: "Display width", value: "121 mm")
        Reading(label: "Display height", value: "76 mm")
        Reading(label: "Thickness", value: "3.1 mm")
        Reading(label: "Picture width", value: "108 mm")
        Reading(label: "Picture height", value: "64.8 mm")
        Reading(label: "Left edge to picture", value: "8.6 mm")
        Divider()
        Text("Top edge to picture").bold()
        LineEdit("4.2 mm").state(.focused)
        Text("Rest the depth rod on the top edge and slide it to the picture.").font(.caption).foregroundStyle(.secondary)
      }
      .frame(width: 290).id("E2")
      Callout(2)
    }
  }
  HStack(spacing: 8) { Text("After the last measurement: The picture is 2.1 mm right of centre and 1.4 mm above it.").id("E3"); Callout(3); Spacer() }
  Separator()
  HBoxLayout(spacing: 8) {
    Label("Name:"); LineEdit("My display").frame(width: 240).id("E4"); Callout(4)
    Spacer()
    PushButton("Cancel"); PushButton("Back"); PushButton("Next", default: true); PushButton("Save").disabled()
  }
}
.padding(16).frame(width: 890)
```

**States.**

- state picture larger than the display: → "The picture can't be wider than the display (121 mm)."
- state picture outside the display: → "These numbers put the picture 3 mm past the right edge."

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Picture | the display with the distance to measure marked | changes with each step |
| Step fields | "Display width", "Display height", "Thickness", "Picture width", "Picture height", "Left edge to picture", "Top edge to picture" | one field per step with a hint on how to hold the callipers; the readings already taken stand above it with a tick and change with a click |
| Offset | worked out from the steps; before the last one it says that it will be there then | "The picture is 2.1 mm right of centre and 1.4 mm above it." |
| Name | "My display" | the name in the member's own library; a name that is taken is refused |

</div>

**Entry and exit.**

- entry: Measure my display on the Boards shelf, or in Cutout when it is set to Displays
- Enter or Next moves to the next measurement; Back returns
- exit: Save, which is there after the seventh measurement, adds the display to My library and to the open project; Cancel or Esc changes nothing

### SCR-ELEC-01 Breadboard view { #scr-elec-01 }

**Kind:** — · **Use cases:** [UC-ELEC-03](#uc-elec-03), [UC-ELEC-04](#uc-elec-04), [UC-ELEC-05](#uc-elec-05) · **Status:** draft

**Purpose.** The breadboard view is where a circuit is planned and tested. It draws the same holes and strips the member has on the bench, and it is also used for perfboard, stripboard and bus-pattern boards.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/elec"
@Screen(title: "night-light — HackCAD", id: "SCR-ELEC-01", device: .fit, chrome: "none")

WindowAndStates(title: "night-light — HackCAD") window: {
AppWindow(type: "Electronics", units: "mm · 0.01 · 0.1 in hole grid", selected: "R1 selected", hint: "Click a hole in each lit strip · Tab skips to the next connection · Esc stops") tools: {
  ToolSets()
  Separator()
  ToolButton("Board"); ToolButton("Place part")
  ToolButton("Route")
  ToolButton("Design check"); ToolButton("Build sheet")
} left: {
  Label("Model tree")
  TreeWidget {
    TreeWidgetItem("Netlist")
    TreeWidgetItem("Breadboard layout", expanded: true) {
      TreeWidgetItem("Arduino Nano") { ProcessChip(process: "bought") }
      TreeWidgetItem("R1 220 Ω") { ProcessChip(process: "bought", on: true) }.selected()
      TreeWidgetItem("D1 LED") { ProcessChip(process: "bought") }
      TreeWidgetItem("S1 button") { ProcessChip(process: "bought") }
      TreeWidgetItem("LDR1") { ProcessChip(process: "bought") }
      TreeWidgetItem("R2 10 kΩ") { ProcessChip(process: "bought") }
      TreeWidgetItem("Wires × 2")
    }
  }
  .frame(maxHeight: .infinity)
  Label("Library")
  ListWidget { ListWidgetItem("Boards"); ListWidgetItem("Parts").selected(); ListWidgetItem("Proto") }
} viewport: {
  VBoxLayout(spacing: 0) {
    ViewStrip {
      ViewSwitcher(view: "Breadboard").id("E1"); Callout(1)
      PushButton("Draw again…").id("E19"); Callout(19)
      PushButton("Fit"); PushButton("Back to 3D").id("E16"); Callout(16)
      ToolButton("Wire", checked: true).border(.separator).id("E12"); Callout(12)
      ToolButton("Promote ▾").border(.separator).id("E10"); Callout(10)
      Spacer()
      Callout(15); ToolButton("Export circuit").border(.separator).id("E15")
      ToolButton("☰", checked: true)
    }
    ZStack(alignment: .bottomTrailing) {
      BoardPicture(picture: "SCR-ELEC-01/breadboard.svg", height: 648, cube: false).id("E2")
      HStack(spacing: 6) { Callout(14); Chip2(text: "7 unmade").id("E14") }.padding(14)
    }
    .id("E5")
  }
  .frame(width: 904, height: 682).id("E11")
} right: {
  HBoxLayout { Callout(7); Label("Not on the board yet").bold() }
  ListWidget { ListWidgetItem("C1 100 nF"); ListWidgetItem("C2 10 µF") }.id("E7")
  HBoxLayout { Callout(6); Label("R1 Resistor, 0.4 W").bold() }
  VBoxLayout(spacing: 4) {
    Label("Both legs land in free holes")
    FormLayout {
      FormRow("Value") { LineEdit("220 Ω") }
      FormRow("Span") { Label("R1 · 4 holes") }
      FormRow("First leg in") { LineEdit("b18") }
      FormRow("Second leg in") { LineEdit("b22") }
    }
    HBoxLayout(spacing: 6) { PushButton("Turn 90°"); PushButton("Take off the board") }
  }
  .padding(6).id("E6")
  Separator()
  HBoxLayout { Callout(8); Label("Wires × 2 · 7 to go").bold() }
  VStack(alignment: .leading, spacing: 2) {
    Label("✓ D9: U1 to R1"); Label("✓ GND: D1 to U1")
    Label("▸ D2: U1 to S1").bold()
    Label("○ GND: S1 to U1"); Label("○ A0: U1 to LDR1"); Label("○ 5V: LDR1 to U1")
    HBoxLayout { PushButton("Remove connection"); Spacer() }
  }
  .padding(6).id("E8")
  Separator()
  HBoxLayout { Callout(9); Label("Wire style").bold() }
  HBoxLayout(spacing: 6) { RadioButton("Flat jumper", checked: true); RadioButton("Flexible"); Spacer() }.padding(6).id("E9")
  Spacer()
} history: {
  Step(label: "Netlist"); Step(label: "Breadboard"); Step(label: "Wires", state: "active")
  RollbackBar()
}
} states: {
  OtherState(when: "While R1 is dragged over the holes", width: 578) {
    ZStack { Image("SCR-ELEC-01/drag.svg").resizable().frame(width: 556, height: 122).id("E3") }.id("E4")
  }
  OtherState(when: "Further down in the panel", width: 260) {
    VBoxLayout(spacing: 4) {
      HBoxLayout { Callout(17); Label("Power rails").bold() }
      FormLayout {
        FormRow("top − rail") { ComboBox(items: ["no net", "GND", "5V"], currentText: "GND") }
        FormRow("top + rail") { ComboBox(items: ["no net", "GND", "5V"], currentText: "5V") }
        FormRow("bottom − rail") { ComboBox(items: ["no net", "GND", "5V"], currentText: "no net") }
        FormRow("bottom + rail") { ComboBox(items: ["no net", "GND", "5V"], currentText: "no net") }
      }
    }
    .id("E17")
    HBoxLayout { PushButton("Delete this board").id("E18"); Callout(18) }
  }
  OtherState(when: "Drawn from a circuit with a part that no breadboard takes", width: 300) {
    VBoxLayout(spacing: 4) {
      HBoxLayout { Callout(20); Label("Not shown here").bold() }
      ListWidget { ListWidgetItem("J1 is soldered onto the surface of a board and has no legs for holes.") }.frame(height: 44)
    }
    .id("E20")
  }
  OtherState(when: "The circuit is only on a milled board yet", width: 420) {
    VBoxLayout(spacing: 4) {
      Label("There is no breadboard or proto board yet.")
      HBoxLayout { PushButton("Add board"); PushButton("Show as breadboard"); Spacer() }
    }
  }
  OtherState(when: "Draw again… was clicked", width: 560) {
    VBoxLayout(spacing: 4) {
      Label("Draw this breadboard again? The parts and wires on it are replaced, also those you placed or moved. Undo brings them back.")
      HBoxLayout { PushButton("Draw again"); PushButton("Keep it"); Spacer() }
    }
  }
  OtherState(when: "A wire is selected", width: 260) {
    VBoxLayout(spacing: 4) { Label("Wire a18 to a5 · flat jumper · 1.3 in · D2"); HBoxLayout { PushButton("Delete the wire"); Spacer() } }
  }
  OtherState(when: "A wire joins what the circuit keeps apart", width: 260) {
    Label("⚠ The wire at a5 joins D2 and GND, which the circuit keeps apart.").foregroundStyle(.red)
  }
  OtherState(when: "A wire is new in the circuit", width: 420) {
    HBoxLayout { Label("The circuit now joins U1.D2 and U1.D3, which it did not before."); PushButton("Undo") }
  }
  OtherState(when: "Promote menu", width: 130) { Label("Milled board"); Label("Perfboard") }
  OtherState(when: "Tools on a perfboard or bus-pattern board", width: 260) {
    HBoxLayout { ToolButton("Wire"); ToolButton("Bridge"); ToolButton("Underside").border(.separator).id("E13"); Callout(13) }
  }
  OtherState(when: "Tools on a stripboard", width: 260) {
    HBoxLayout { ToolButton("Wire"); ToolButton("Cut strip"); ToolButton("Underside"); Spacer() }
  }
}
```

**States.**

- state empty: no parts on the layout → "Drag a part from the Parts shelf onto the holes."
- state no connections yet: the netlist has no connections → the Wires panel reads "No connections yet. Draw a wire, paste a pin list, or choose a pin map."
- state complete: no connection left → the Wires panel reads "Every connection is made." with a green tick
- state extra wire: a wire, a bridge or a strip joins pins that the netlist keeps apart → the wire has a red outline and the marker "Extra connection", and the Wires panel gives the reason, for example "The wire at a5 joins D2 and GND, which the circuit keeps apart."
- state two named nets: a wire would join 5V and GND → the wire is not added, and the message under the board reads "This wire would join 5V and GND. Nothing was changed."
- state rail without a name: a rail has no net → the rail shows "+ (no net)", and Power rails in the panel offers the nets of the circuit
- state not for milling: Design check is started while a board with holes is shown → "The design check is for boards that are milled. The holes of this board join its parts.", with a button that opens the milled board when the project has one
- state new in the circuit: a wire, solder or a mended strip joined pins that the circuit did not connect → the message under the board reads, for example, "The circuit now joins U1.D2 and U1.D3, which it did not before." with the button "Undo"
- state no breadboard: Breadboard is chosen and the project has none → "There is no breadboard or proto board yet." with the button "Add board", and, when the circuit has parts, "Show as breadboard", which draws one from the circuit
- state two boards: a board stands beside this one → the tools change one of them, and "Edit here" over the other makes that one the board to change
- state selected in another view: a part, net or connection was clicked in any view → it lights up in every open view and in the tree, and the panel Circuit lists its connections and its places; a part that this board does not have reads, for example, "Breadboard: D1 is not on this board"
- state drawn from the circuit: a breadboard was made by E19 → the message under the board reads "This breadboard is yours to change. It does not follow later changes of the circuit board.", and adds which parts are not shown and how many connections are still open
- state working it out: a large circuit takes time → the message under the board reads "Finding a place for every part and wire…" with "Stop", Esc stops too, the window stays usable, and nothing has changed after a stop

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| View switcher | Board · Breadboard · Schematic | top left of the viewport; the current view is filled, and a click shows that view alone, with the board of its kind that was open last; "Split" shows a second view beside it; over each view stand its name and a line that says what it is for |
| Proto board | the layout's type and size | the board from above with column 1 at the left, its holes at their real 0.1 in pitch, with column numbers and row letters; a breadboard and a bus-pattern board have row j at the top and row a at the bottom, as on the bench, and rails marked + and − with their net; perfboard and stripboard have row a at the top |
| Hole glow | the holes under the part being dragged | green ring and a tick for a good hole, red ring and a cross for a bad one |
| Part ghost | the part being dragged | a dashed outline over its holes; turns red with one line at the pointer when the drop is not allowed, for example "Both leads of R1 are in column 18, so it does nothing." |
| Joined holes | the hole under the pointer | every hole joined to it opens as a larger light square on one outlined band that runs through them, and a tooltip reads "Column 19, rows f–j: LDR1 leg, R2 leg · A0", with the net name at the end if it has one, or "free" when nothing is in them |
| Placement panel | the selected part | value (for example 220 Ω), span ("R1 · 4 holes"), the hole of each leg of a two-legged part, which can be typed, or the holes used, "Turn 90°" and "Take off the board"; above them "Both legs land in free holes", or for a larger part how many of its legs do, as in All 30 legs land in free holes |
| Parts to place | parts in the netlist that are not on this layout | heading "Not on the board yet"; pick a part, then click a hole; the list empties as parts land |
| Wires panel | the netlist's connections | heading "Wires × 2 · 7 to go"; one row per connection, such as "D2: U1 to S1": ✓ in front of one that is made, ▸ and bold for the next one, ○ for the others; a click on one still to make makes it the next; under the list "Remove connection" for the picked row; a wire selected on the board is named with its length above "Delete the wire" |
| Wire style | "Flat jumper" or "Flexible" | applies to the next wire; flat wires lie straight, and a selected one shows its length in inches; flexible wires arch over the board |
| Promote | "Milled board", "Perfboard" | a menu in the strip of the view, for boards with holes that are drawn here; opens DLG-ELEC-02 |
| Next connection | the first connection still to make | while the Wire tool is on, its two strips turn blue with a dashed line between them |
| Wire, Bridge, Cut strip tools | — | small buttons in the strip of the view, in the toolbar as Route and on the key W for Wire; Bridge is shown for perfboard and bus-pattern boards, Cut strip for stripboard |
| Underside | a toggle beside these tools | shown for perfboard, stripboard and bus-pattern boards; shows the board turned over, labelled "Underside (flipped on X)", with column 1 at the right, readable words and the parts of the top as ghosts |
| Status block | unmade connections of this layout | lower right; reads "7 unmade", then "0 unmade" when the layout is complete |
| Export circuit | — | in the menu of the view (right-click), in the File menu and in the search of an electronics project; saves the circuit as a `.json` file for HackBench; grey, with "The circuit has no parts yet.", while the netlist has no parts |
| Back to 3D | — | at the right of the view switcher; closes the views of the circuit and shows the model again; the board stays in the model tree |
| Power rails | the nets of the circuit | heading "Power rails" with a list of nets for each rail, "no net" first; shown for a breadboard with rails and for a bus-pattern board, also while no part is selected |
| Delete this board | — | takes the layout away; its parts stay in the circuit |
| Draw a breadboard | the circuit | a button beside the view switcher while the view Breadboard shows a board with holes. Over a proto board it reads "Show as breadboard" and opens the breadboard of the project, or makes one when there is none. Over a breadboard it reads "Draw again…" and asks first: "Draw this breadboard again? The parts and wires on it are replaced, also those you placed or moved. Undo brings them back." with "Draw again" and "Keep it" |
| Not shown here | the parts of the circuit that cannot stand on a breadboard | heading "Not shown here" in the properties; one line for each part with the reason, for example "J1 is soldered onto the surface of a board and has no legs for holes."; gone when every part has a place |

</div>

**Entry and exit.**

- entry: adding a proto board, double-clicking "Breadboard layout" in the tree or pressing Enter on it, Place part, or Breadboard in the switcher; with more than one board the list in the strip of the view changes between them
- drag a part from the library or pick it in Parts to place; release or click to drop it; R turns it by 90°; a part that sits is dragged to other holes, and Delete takes it off the board
- drag a lead of a two-lead part to another hole within its reach to stretch it
- W starts the Wire tool; click a hole, with Shift+click the holes to bend at, then the last hole; Backspace takes a bend back; the next connection then lights up; Tab skips to the following one and Shift+Tab goes back; Esc stops
- with Bridge, click between two pads to join them and again to part them; drag over a row of pads for a solder trail
- with Cut strip, click a free hole to cut the strip there and again to restore it
- Delete on a wire removes the wire; its connection shows as a dashed line again, and the message under the board offers "Remove the connection too"
- right-click a connection ▸ Remove connection, or the button under the list, takes it out of the netlist; a wire that made it stays and is then an extra one

### SCR-ELEC-02 Board view { #scr-elec-02 }

**Kind:** — · **Use cases:** [UC-ELEC-01](#uc-elec-01), [UC-ELEC-02](#uc-elec-02), [UC-ELEC-04](#uc-elec-04), [UC-ELEC-05](#uc-elec-05), [UC-ELEC-08](#uc-elec-08), [UC-ELEC-09](#uc-elec-09) · **Status:** draft

**Purpose.**

The board view is where a one- or two-layer board is drawn, routed and checked. The same view shows boards linked from KiCad, with editing turned off.

The view covers the 3D view of the Model workspace; the panel on the right belongs to it. The four tools Board, Place part, Route and Design check open it, and Board to 3D or any other tool goes back to the model.

The colours are our own: bare board green, top copper orange, bottom copper plum, guides magenta, faults red, connections still open blue. Parts on the bottom have a dashed outline, so that a side is never told by its colour alone. The size and corner of a new board are our own values too.

In the running app a part that is dragged keeps its traces where they are; stretching them is the next step (S5). Until then, delete the traces that no longer fit and click Assist, or draw them again with Delete and re-route.

The picture also shows what later issues add: overlaps and the case.

**As built (#125).** Mill this board stands in the panel below the design check and not in the toolbar, because what it says and asks needs room: the machine, the errors, the open connections and what the job leaves out. The gaps are those of the milling job, so they show only once the board has a job; they follow every edit of the board. In the picture the button to choose a finer bit is drawn at the mark; in the app it is in the panel, below the list of the gaps.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/elec"
@Screen(title: "pocket-arcade — HackCAD", id: "SCR-ELEC-02", device: .wide)

AppWindow(type: "Electronics", units: "mm · 0.01", selected: "U2, J1 and net SCL selected", hint: "Clear 1 overlap first.") tools: {
  ToolSets()
  Separator()
  ToolButton("Board"); ToolButton("Place part"); ToolButton("Route")
  ToolButton("Auto layout ▾").id("E10"); Callout(10)
  ToolButton("Place from case"); ToolButton("Design check"); ToolButton("Build sheet")
} left: {
  Label("Model tree")
  TreeWidget {
    TreeWidgetItem("Netlist")
    TreeWidgetItem("Controller board", expanded: true) {
      ProcessChip(process: "CNC")
      TreeWidgetItem("Controls (10)")
      TreeWidgetItem("Thumbstick")
      TreeWidgetItem("U2 ADC").selected()
      TreeWidgetItem("Pi Zero 2 W") { ProcessChip(process: "bought") }
      TreeWidgetItem("USB-C charger")
      TreeWidgetItem("microSD socket")
      TreeWidgetItem("Power switch")
      TreeWidgetItem("J1 jumper")
    }
    TreeWidgetItem("Front shell") { ProcessChip(process: "print") }
    TreeWidgetItem("Back shell") { ProcessChip(process: "print") }
  }
  .frame(maxHeight: .infinity)
  Label("Library")
  ListWidget { ListWidgetItem("Boards"); ListWidgetItem("Controls"); ListWidgetItem("Power") }
} viewport: {
  VBoxLayout(spacing: 0) {
    ViewStrip {
      ViewSwitcher(view: "Board").id("E1"); Callout(1)
      Spacer()
      HBoxLayout(spacing: 4) {
        PushButton("Top copper", default: true); PushButton("Bottom copper"); PushButton("Other side", default: true); PushButton("Silkscreen", default: true); PushButton("Drill", default: true)
      }
      .id("E4")
      Callout(4)
      PushButton("Make trace").id("E14"); Callout(14)
      PushButton("Fit"); ComboBox(items: ["Case outline", "No outline"], currentText: "Case outline").id("E21"); Callout(21); PushButton("Board to 3D").id("E16"); Callout(16)
    }
    ZStack {
      ZStack { ZStack { ZStack { BoardPicture(picture: "SCR-ELEC-02/board.svg", height: 592).id("E9") }.id("E11") }.id("E12") }.id("E13")
    }
    .id("E18")
    HBoxLayout(spacing: 8) {
      Text("ⓘ"); Label("This board has 64 connections. KiCad is a better tool for it.")
      PushButton("Link a KiCad file"); PushButton("Not now"); Callout(20)
      Spacer()
    }
    .padding(.horizontal, 8).frame(height: 56).id("E20")
  }
  .frame(width: 904, height: 682)
} right: {
  VBoxLayout(spacing: 4) {
    Label("Board").bold()
    HBoxLayout(spacing: 4) {
      VBoxLayout(spacing: 4) {
        HBoxLayout(spacing: 4) { Label("Width:"); LineEdit("220 mm"); Label("Height:"); LineEdit("88 mm") }
        HBoxLayout(spacing: 4) { Label("Corner radius:").frame(width: 84); LineEdit("22 mm"); Label("Thickness:"); LineEdit("1.6 mm") }
        HBoxLayout(spacing: 4) { PushButton("Add hole"); PushButton("Keep-out area") }
      }
      .id("E2")
      Callout(2)
    }
    HBoxLayout(spacing: 4) { Label("Copper layers:"); ComboBox(items: ["1 (single-sided)", "2 (double-sided)"], currentText: "2 (double-sided)").id("E3"); Callout(3) }
    Separator()
    HBoxLayout { Label("U2 ADC").bold(); Callout(5) }
    GridLayout(columns: 2, spacing: 4) {
      HBoxLayout(spacing: 4) { Label("X:"); LineEdit("−44 mm") }
      HBoxLayout(spacing: 4) { Label("Y:"); LineEdit("22 mm") }
      HBoxLayout(spacing: 4) { Label("Rotation:"); LineEdit("0°") }
      HBoxLayout(spacing: 4) { Label("Side:"); ComboBox(items: ["Top", "Bottom"], currentText: "Top") }
      HBoxLayout(spacing: 4) { Label("Height:"); LineEdit("3 mm") }
      PushButton("Take off the board")
    }
    .id("E5")
    Separator()
    HBoxLayout { Label("Rules").bold(); Callout(6) }
    VBoxLayout(spacing: 3) {
      HBoxLayout(spacing: 4) { Label("Width:"); LineEdit("0.6 mm"); Label("Clearance:"); LineEdit("0.4 mm") }
      Text("From the 30° V-bit at 0.1 mm").foregroundStyle(.secondary)
      PushButton("Change bit")
    }
    .id("E6")
    Separator()
    HBoxLayout { Label("Route · SCL").bold(); Callout(7) }
    VBoxLayout(spacing: 4) {
      Label("U2 SCL to Pi GPIO 3")
      HBoxLayout(spacing: 4) { PushButton("Assist"); PushButton("Lock"); PushButton("Delete") }
      HBoxLayout(spacing: 4) { Label("Width:"); LineEdit("0.6 mm"); Label("Layer:"); ComboBox(items: ["Top copper", "Bottom copper"], currentText: "Top copper") }
    }
    .id("E7")
    Separator()
    HBoxLayout { Label("J1 jumper").bold(); Callout(15) }
    VBoxLayout(spacing: 4) {
      HBoxLayout(spacing: 4) { Label("Length"); Label("0.2 in"); Label("Pad"); LineEdit("2") }
      HBoxLayout(spacing: 4) { Label("Drill"); LineEdit("0.9"); PushButton("Use 0 Ω resistor") }
      HBoxLayout(spacing: 4) { PushButton("Make trace"); PushButton("Delete") }
    }
    .id("E15")
    Separator()
    HBoxLayout(spacing: 4) { HBoxLayout(spacing: 4) { Label("Connections made:"); Label("63 / 64") }.id("E19"); Callout(19) }
    HBoxLayout { PushButton("Design check"); PushButton("Tidy routing"); Callout(8) }
    VBoxLayout(spacing: 4) {
      Text("⚠ 1 error · 1 unrouted").foregroundStyle(.red).bold()
      ListWidget { ListWidgetItem("SDA and 5V overlap"); ListWidgetItem("SCL is not routed") }
    }
    .id("E8")
    HBoxLayout(spacing: 4) {
      PushButton("Mill this board").id("E17")
      Callout(17)
    }
    Spacer()
  }
  .padding(.horizontal, 6)
} history: {
  Step(label: "Board outline"); Step(label: "Controls"); Step(label: "Pi and power"); Step(label: "Pin map"); Step(label: "Traces"); Step(label: "J1"); Step(label: "Move U2", state: "active")
  RollbackBar()
}
```

**States.**

- state new board: no outline yet → millimetre grid and the hint "Drag a rectangle from the centre, or type the size", with OK and Cancel below the fields
- state no bit chosen: the project has no machine and bit → the rules read 0.6 mm and 0.4 mm with "Not checked against a bit" and "Choose bit"
- state all routed and no errors: → green tick and "0 errors · 0 unrouted"
- state assist failed: no path for the net → nothing changes, and the hint bar names the nets in the way: "No room for SDA. 5V and GND are in the way." with Unlock them and try again where the traces in the way are locked, Use 2 layers on a board with one copper layer, and Make jumper. No jumper up to 2.0 in either: the reason is given and the board stays as it was
- state dragging a part: its traces stretch; after a pause they are re-routed and the old place of the part stays as a faint ghost. As built the traces stay where they are; stretching and re-routing are not built yet (#132)
- state overlap open: Mill this board is disabled, with "Clear 1 overlap first.". Not built yet (#132)
- state linked board: the board comes from KiCad → every editing tool is disabled, and the panel of SCR-ELEC-04 is shown; Board, Design check and Board to 3D stay enabled
- state part without height: after Board to 3D → "2 parts have no height: C3, J2. Type a height."
- state job out of date: the board changed after its milling job was made → Mill this board reads Update job, with "The milling job is older than the board. Update the job first."
- state extra copper: a trace or a via joins pins that the netlist keeps apart → it has a red outline and the marker "Extra connection"; nothing is removed

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| View switcher | Board · Breadboard · Schematic | as in SCR-ELEC-01; without a milled board the view reads "There is no circuit board to mill yet." with the button "Add board" |
| Outline fields | outline (a rectangle, or a sketch of the project), width, height, corner radius and thickness; "Add hole" and "Keep-out area" | typed while the outline is dragged, and a typed value stays while the drag goes on; Tab moves to the next field; a new board starts with 100 × 60 mm and 3 mm corners |
| Layers | 1 or 2 copper layers | "1 (single-sided)" or "2 (double-sided)" |
| Layers | "Top copper", "Bottom copper", "Other side", "Silkscreen", "Drill" | the pressed copper layer is the one that is drawn on: it is on top and cannot be hidden, and X swaps the two; Other side shows or hides the copper of the other side; a board with one copper layer has it on the bottom, and Top copper then offers a second layer; Fit beside them shows the whole board |
| Part panel | the selected part | X, Y, Rotation, Side (Top, Bottom), Height and Take off the board; X and Y are measured from the board's centre to the middle of the part, for a control to the middle of its shaft or lever |
| Rules | width and clearance from the bit | two fields, below them "From the 30° V-bit at 0.1 mm" and "Change bit" with the kind, angle, tip or diameter and depth of the bit; a smaller value is refused with the smallest allowed, which a button takes |
| Route panel | the selected trace, via or keep-out area, the net that is lit, or the traces that are drawn next | its net, Assist, Width, Layer on a two-layer board, Lock, Delete, and Via while drawing; for a net that is only lit its name and Assist; while a way is looked for, Assist reads Stop |
| Design check result | the last check, with Tidy routing beside Design check | "0 errors · 0 unrouted", or a list; clicking a row zooms to the place and offers what repairs it; a line below says that emergency stops, batteries, cables and modules are checked with the board closed |
| Airwires | connections not yet made | dashed blue lines from pad to pad, on the paper |
| Auto layout | "Whole board", "Selected parts" | runs the layout and opens SCR-ELEC-05. Not built yet (#131) |
| Overlap mark | traces of different nets that touch or come too close | red hatching over the overlap, with the fix chip of SCR-ELEC-05 beside it. Not built yet (#132) |
| Case outline ghost | the case, or a line 10 mm outside the board while there is no case | violet dashed outline labelled REF around the board, seen from above; not selectable, not exported and not seen by the design check, and a sketch chosen in the list is drawn inside it in the same way. The case is the body of the tool Enclosure, a body with openings of the tool Cutout for this board, and a drawn body that covers at least a third of the board in plan |
| Drive chip | a part that took its place from an opening, and a part that an opening follows | "Case → Part" or "Part → Case" beside the part, when the board is large enough on the screen; clicking the arrow swaps the direction. An opening that the tool Cutout made for a part follows that part always and has no chip |
| Make jumper, Make trace | the selected trace, airwire or jumper | one button in the strip of the view, which reads Make trace while a jumper is selected, and the right-click menu; J is the shortcut for Make jumper; also offered where the design check lists an open connection or a trace at fault. An overlap is a selection of its own with #132 |
| Jumper panel | the selected jumper | "J1 jumper", length in inches, such as 0.2 in, pad and drill size, and "Use 0 Ω resistor", or Use a wire for a resistor; "Make trace" and "Delete" |
| Board to 3D | at the right of the view switcher | shows the board as a solid with component bodies, and lists parts without a known height |
| Mill this board | the board and its milling job | in the panel, below the design check: makes the milling job and opens the CAM tab with it; while the design check has errors it stays here and lists them, and with open connections it asks first, with "Mill it with open connections"; without exactly one machine that is marked for circuit boards it asks for the machine; once there is a job that fits the board it reads "Go to the milling job"; below it a list of what the job does not make, each with its place |
| Gap marks | gaps the bit of the job cannot cut | an amber ring around each on the board with "0.28 mm gap, the bit needs 0.4 mm"; the same gaps as a list in the panel, where a click goes to the place, and Choose a finer bit, which opens the isolation on the CAM tab. At most eight rings have their words on the board, the list has all |
| Connections made | connections made of the total | "9 / 10" in the panel of the board |
| KiCad suggestion | boards over 50 connections | "This board has 64 connections. KiCad is a better tool for it." with Link a KiCad file and Not now, in the panel; Not now is kept with the board. Link a KiCad file opens DLG-ELEC-01 with that card picked; the board that is drawn stays |
| Show as reference | "Case outline", "No outline", or the case with one of the sketches | a list beside Fit; it only changes what is shown over the board |

</div>

**Entry and exit.**

- entry: Board in the switcher, a board in the tree or its step, promotion, or Board, Place part, Route and Design check in the toolbar; a tool that is not of the board shows the model again
- drag parts from the library, or click one that is not on the board yet; dashed guides appear when centres line up with another part within 0.5 mm; a connector within 3 mm of the outline turns outward and snaps to it
- F puts the selected part on the other side; R turns it by 90°, also before it is put down
- with Route, click a pad, click to bend, and finish on a pad; Shift keeps to 45°, Backspace takes the last bend back, Esc gives the trace up; V drops a via on a two-layer board; a pad of another net is refused with the reason, and one that no net joins offers "Connect and finish"
- Assist routes the selected net; clicking a bend afterwards lets the member move it. It goes round locked traces, and a trace drawn by hand is locked; unlocked traces of other nets make room. A search that lasts longer says so and can be ended with Stop or Esc; a part that is not on the board yet is named, and its connection stays open
- drag a trace segment or a bend to move it, a double-click adds a bend; right-click a net ▸ Delete and re-route, Lock, Add a via here or Delete; Tidy routing re-routes every trace that is not locked, where that makes them shorter
- dragging a part never blocks; releasing it keeps the new place
- J turns the selection into a jumper, drawn as a dashed arc with its name; right-click a jumper ▸ Make trace turns it back, or keeps it and names the nets in the way. With a net lit, right-click an empty place ▸ Add jumper for the net here, to the right or upwards, with its length
- with a part selected, Place from case, then click a screen window or button hole in the case: the openings on the side of the part light up, Tab and Enter pick one with the keys, and without a part selected the first click picks it. A round opening takes the part by its centre, another by the middle of its outline. Dragging a part that follows the case moves nothing and offers Let go of the case; a pair that would depend on each other is refused with both names; when an opening is no longer found the part stays and the panel offers to pick again
- a sketch that lies parallel to the board can be shown as a reference over it with Show as reference; the choice is not kept with the project. The outline of a single face is not offered

### SCR-ELEC-03 Schematic view { #scr-elec-03 }

**Kind:** — · **Use cases:** [UC-ELEC-05](#uc-elec-05) · **Status:** draft

**Purpose.**

The schematic shows the circuit with standard symbols, for checking against a datasheet or showing to someone. It is drawn from the netlist each time the circuit changes and is read-only in version 1 as far as connections go. Its symbols can be moved and turned, and they stay where they were put when the circuit changes.

As long as nothing was moved, the drawing is laid out anew with each change of the circuit: what feeds the controller stands on its left, what it drives on its right, supplies point up and grounds point down. Once a symbol was moved, all symbols keep their places, and a part that is added later gets a free place.

A supply and a ground are never drawn as long lines: every pin on them has its own mark with the name of the net, so that no line has to cross the page for them.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/elec"
@Screen(title: "night-light — HackCAD", id: "SCR-ELEC-03", device: .wide)

AppWindow(type: "Electronics", units: "mm · 0.01 · 0.1 in hole grid", selected: "R1 selected", hint: "Drag the part or press an arrow key to move it, press R to turn it. Its lines follow, and the circuit stays the same") tools: {
  ToolSets()
  Separator()
  ToolButton("Board"); ToolButton("Place part"); ToolButton("Wire"); ToolButton("Promote ▾"); ToolButton("Design check"); ToolButton("Build sheet")
} left: {
  Label("Model tree")
  TreeWidget {
    TreeWidgetItem("Netlist")
    TreeWidgetItem("Breadboard layout", expanded: true) {
      TreeWidgetItem("Arduino Nano") { ProcessChip(process: "bought") }
      TreeWidgetItem("R1 220 Ω") { ProcessChip(process: "bought", on: true) }.selected()
      TreeWidgetItem("D1 LED") { ProcessChip(process: "bought") }
      TreeWidgetItem("S1 button") { ProcessChip(process: "bought") }
      TreeWidgetItem("LDR1") { ProcessChip(process: "bought") }
      TreeWidgetItem("R2 10 kΩ") { ProcessChip(process: "bought") }
      TreeWidgetItem("Wires × 9")
    }
  }
  .frame(maxHeight: .infinity)
  Label("Library")
  ListWidget { ListWidgetItem("Boards"); ListWidgetItem("Parts"); ListWidgetItem("Proto") }
} viewport: {
  VBoxLayout(spacing: 0) {
    ViewStrip {
      ViewSwitcher(view: "Schematic").id("E1"); Callout(1)
      ToolButton("Split ▾")
      Spacer()
      PushButton("Back to 3D")
      Label("Symbols"); ComboBox(items: ["ANSI", "IEC"], currentText: "ANSI").frame(width: 80).id("E4"); Callout(4)
      ToolButton("Tidy layout").border(.separator).id("E5"); Callout(5)
      ToolButton("☰", checked: true)
    }
    ZStack { BoardPicture(picture: "SCR-ELEC-03/schematic.svg", height: 604, cube: false).id("E2") }.id("E3")
    HBoxLayout(spacing: 8) {
      Text("ⓘ"); Label("Read-only in this version. Change connections on the breadboard or board.").id("E6"); Callout(6)
      Spacer()
    }
    .padding(.horizontal, 10).frame(height: 44)
  }
  .frame(width: 904, height: 682)
} right: {
  Label("Circuit")
  Label("R1 · 220 Ω").bold()
  Label("Pin 1: net D9")
  Label("Pin 2: net LED_A")
  Label("Breadboard: b18, b22")
  Spacer()
} history: {
  Step(label: "Netlist"); Step(label: "Breadboard"); Step(label: "Wires")
  RollbackBar()
}
```

**States.**

- state empty: the netlist has no parts → "Nothing to draw yet. Add a part on a breadboard or board."
- state part without a symbol: the library part has none → a box with its pin names
- state selected: the part or net is highlighted here, in the other views and in the tree, and the panel Circuit lists each pin with its net and the holes of the part
- state too large: the circuit has more pins than can be drawn → a sentence says so in place of the drawing
- state too many to tidy: the circuit has more than 500 parts → the symbols after the 500th stand in rows below the others, with the names of their nets in place of lines, and no symbol can be moved; a sentence says so when it is tried

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| View switcher | Board · Breadboard · Schematic | as in SCR-ELEC-01 |
| Symbols | one per part in the netlist | ANSI or IEC symbols, as E4 has it, with designator and value and the names of the pins that need one; a controller is a box with its pins in groups: power, ground, analog, digital and bus |
| Nets | the netlist | lines with a dot where three or more ends meet, and none where lines only cross; a supply, a ground and a long run have the name of the net at every pin instead of lines |
| Symbol style | "ANSI", "IEC" | a list after the word "Symbols" in the strip of the view; kept with the project, and a new project starts with ANSI |
| Tidy layout | — | a button in the strip of the view; lays out every symbol again after "This moves symbols you placed." is confirmed with "Tidy layout"; "Keep them" leaves all as it is; one undo brings the old places back |
| Read-only note | — | "Read-only in this version. Change connections on the breadboard or board." |

</div>

**Entry and exit.**

- entry: Schematic in the switcher, or Netlist in the tree, by a double-click, Enter or "Open schematic" in its menu
- drag a symbol to tidy the drawing; it moves in steps of 2.54 mm, dashed lines show how its pins stay joined, and its lines are drawn anew where it is dropped. The arrow keys move the selected symbol by one step, with Shift by five, and R turns it. Where there is no room it goes back, and the message names what needs the room. Esc lets go, undo works, and the circuit is never changed; dragging beside a symbol moves the paper, and the wheel zooms
- clicking a symbol or net selects it in every view, and Esc selects nothing; Split shows the schematic beside the board or breadboard
- trying to draw, delete or reconnect a line shows E6 in the hint bar

### SCR-ELEC-04 Linked board panel { #scr-elec-04 }

**Kind:** — · **Use cases:** [UC-ELEC-02](#uc-elec-02), [UC-ELEC-08](#uc-elec-08) · **Status:** draft

**Purpose.**

This panel and its banner belong to a board that is linked from KiCad. They show where the board comes from, what the last reload changed, and how to take an editable copy.

A board from KiCad uses the page of SCR-ELEC-02, with its editing tools disabled. The panel takes the place of the settings of the board. Design check stays enabled, but only says that KiCad checks this board.

HackCAD never guesses in silence: what it cannot read in the file is listed under the parts, such as copper areas, traces on inner layers or a part without a 3D model. The sentences give the place as KiCad shows it, with y pointing down.

The banner and the amber states are kept by the window and not by the project. They are worked out again when the project is opened.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/elec"
@Screen(title: "pocket-arcade — HackCAD", id: "SCR-ELEC-04", device: .fit, chrome: "none")

WindowAndStates(title: "pocket-arcade — HackCAD") window: {
AppWindow(type: "Electronics", units: "mm · 0.01", selected: "Controller board selected", hint: "This board comes from KiCad. Change it there, or click Make a copy.") tools: {
  ToolSets()
  Separator()
  ToolButton("Board")
  ToolButton("Place part").disabled(); ToolButton("Pin map").disabled(); ToolButton("Route").disabled()
  ToolButton("Enclosure"); ToolButton("Design check"); ToolButton("Board to 3D")
} left: {
  Label("Model tree")
  TreeWidget {
    TreeWidgetItem("Controller board", expanded: true) {
      TreeWidgetItem("") { Chip2(text: "Linked · KiCad", color: .purple, width: 94) }
    }.selected()
    TreeWidgetItem("Enclosure base") { ProcessChip(process: "print") }
    TreeWidgetItem("Enclosure lid") { ProcessChip(process: "print") }
  }
  .frame(maxHeight: .infinity)
  Label("Library")
  ListWidget { ListWidgetItem("Boards"); ListWidgetItem("Controls"); ListWidgetItem("Power") }
} viewport: {
  VBoxLayout(spacing: 0) {
    HBoxLayout(spacing: 10) {
      Text("ⓘ")
      Label("Controller board reloaded from KiCad: 2 parts moved, 1 hole added.").bold()
      Callout(2)
      Spacer()
      PushButton("Show changes", checked: true); PushButton("Dismiss")
    }
    .padding(.horizontal, 10).frame(height: 44).border(.blue).id("E2")
    ViewStrip { ViewSwitcher(view: "Board"); Spacer() }
    BoardPicture(picture: "SCR-ELEC-04/linked.svg", height: 560)
    Spacer()
  }
  .frame(width: 904, height: 682)
} right: {
  VBoxLayout(spacing: 8) {
    HBoxLayout { Label("Linked board").bold(); Spacer(); Chip2(text: "Linked · KiCad", color: .purple).id("E1"); Callout(1) }
    Label("pocket-arcade.kicad_pcb")
    Text("✓ Up to date · saved 14:32").foregroundStyle(.green)
    HBoxLayout { PushButton("Make a copy").id("E4"); Callout(4); Spacer() }
    Separator()
    HBoxLayout { Label("Last changes").bold(); Callout(3) }
    ListWidget {
      ListWidgetItem("Moved · SW9").selected(); ListWidgetItem("Moved · SW10"); ListWidgetItem("Added · hole H5")
    }
    .id("E3")
    Separator()
    HBoxLayout { Label("Parts").bold(); Callout(6) }
    ListWidget {
      ListWidgetItem("J1 · 3.2 mm"); ListWidgetItem("J2 · 1.9 mm"); ListWidgetItem("JS1 · 2 mm estimated"); ListWidgetItem("SW1 · 4.3 mm"); ListWidgetItem("SW9 · 4.3 mm"); ListWidgetItem("SW10 · 4.3 mm"); ListWidgetItem("U1 · 5 mm"); ListWidgetItem("U2 · 1.8 mm")
    }
    .id("E6")
    Label("Not taken from the file:").foregroundStyle(.secondary)
    Label("2 copper areas are not shown.").foregroundStyle(.secondary)
    Spacer()
  }
  .padding(.horizontal, 6)
} history: {
  Step(label: "Board (linked)"); Step(label: "Enclosure")
  RollbackBar()
}
} states: {
  OtherState(when: "The banner when the KiCad file cannot be found", width: 700) {
    HBoxLayout(spacing: 10) {
      Text("⚠").foregroundStyle(.orange)
      Label("Can't find pocket-arcade.kicad_pcb. Showing the version from 7 Dec.").bold()
      Spacer()
      PushButton("Locate file").id("E5"); Callout(5); PushButton("Dismiss")
    }
    .padding(8).border(.orange)
  }
  OtherState(when: "The banner when the changed file cannot be read", width: 700) {
    HBoxLayout(spacing: 10) {
      Text("⚠").foregroundStyle(.orange)
      Label("The KiCad file changed but can't be read. Still showing the last good version.").bold()
      Spacer()
      PushButton("Try again"); PushButton("Dismiss")
    }
    .padding(8).border(.orange)
  }
  OtherState(when: "The panel after a reload was undone", width: 300) {
    VBoxLayout(spacing: 6) {
      Text("The KiCad file is not the one shown, as a reload was undone.").foregroundStyle(.orange)
      HBoxLayout { PushButton("Reload"); Spacer() }
    }
  }
  OtherState(when: "Make a copy is disabled on a board with more than two copper layers", width: 300) {
    VBoxLayout(spacing: 6) {
      HBoxLayout { PushButton("Make a copy").disabled(); Spacer() }
      Text("This board has 4 copper layers. HackCAD boards have one or two.").foregroundStyle(.secondary)
    }
  }
}
```

**States.**

- state up to date: no banner; the panel reads "✓ Up to date · saved 14:32", or the day when it was not saved today
- state missing: the file cannot be found → amber banner "Can't find pocket-arcade.kicad_pcb. Showing the version from 7 Dec." with Locate file
- state cannot reload: the changed file does not read → amber banner "The KiCad file changed but can't be read. Still showing the last good version." with Try again; the panel adds the first problem that was found; the next change of the file is read without a click
- state broken references: something that a step used is gone → the banner adds "1 step lost what it used: NAME (ITEM)." with the names of the step and of the item, and the step turns red in History
- state too many layers: the file has more than two copper layers → Make a copy is disabled with "This board has 4 copper layers. HackCAD boards have one or two."
- state reload undone: the board was put back with Undo → the panel reads "The KiCad file is not the one shown, as a reload was undone." with Reload; nothing is reloaded until the file changes again or Reload is clicked
- state on another computer: the path leads to another computer → "pocket-arcade.kicad_pcb is on another computer, which is asked only when you click Reload." with the version that is shown, and Reload

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Linked chip | "Linked · KiCad" | violet with a small lock, on the panel and in the tree on a row of its own under the board; hovering shows the path of the file, when it was saved and the last change |
| Reload banner | the changes found | above the viewport: "Controller board reloaded from KiCad: 2 parts moved, 1 hole added." with Show changes and Dismiss; with nothing moved it says "no part and no hole changed" |
| Last changes | added, removed and moved parts, holes and connectors, another height or size, and another outline or thickness | a list with one row for each, such as "Moved · SW1", "Moved · connector J1" and "Added · hole H5"; clicking a row zooms to it; Show changes in the banner brings it into view |
| Make a copy | — | asks "The copy can be edited here and will no longer follow KiCad." with Make a copy and Cancel, in the line above the board |
| Locate file | — | shown when the file is missing; picks the file's new place |
| Parts | designator and height from the file | read-only; a height that nobody gave is marked, such as "U1 · 2 mm estimated"; clicking a row selects the part; below the list, under "Not taken from the file:", one sentence for everything that was left out or simplified, with its place in the file |

</div>

**Entry and exit.**

- entry: selecting a linked board
- an editing tool used on the board shows "This board comes from KiCad. Change it there, or click Make a copy."
- exit: Make a copy adds "Controller board (copy)" to the tree, selected; the linked board stays in the project

### SCR-ELEC-05 Layout result card and fix chip { #scr-elec-05 }

**Kind:** — · **Use cases:** [UC-ELEC-04](#uc-elec-04) · **Status:** draft

**Purpose.** The card under the board reports what auto layout did. It names any connection that is still open and what is in its way, and it offers the next step. The fix chip appears right beside an overlap while a part is being moved.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/elec"
@Screen(title: "night-light — HackCAD", id: "SCR-ELEC-05", device: .fit, chrome: "none")

WindowAndStates(title: "night-light — HackCAD") window: {
AppWindow(type: "Electronics", units: "mm · 0.01 · width 0.6 · clearance 0.4", selected: "S1 selected", hint: "Traces re-route when you pause · red hatching marks an overlap of different nets") tools: {
  ToolSets()
  Separator()
  ToolButton("Board"); ToolButton("Place part"); ToolButton("Route"); ToolButton("Make jumper"); ToolButton("Make trace"); ToolButton("Auto layout ▾"); ToolButton("Design check"); ToolButton("Build sheet"); ToolButton("Board to 3D"); ToolButton("Mill this board").disabled()
} left: {
  Label("Model tree")
  TreeWidget {
    TreeWidgetItem("Netlist")
    TreeWidgetItem("Breadboard layout", hasChildren: true)
    TreeWidgetItem("Milled board", expanded: true) {
      ProcessChip(process: "CNC")
      TreeWidgetItem("Parts × 6", expanded: true) {
        TreeWidgetItem("U1 Nano"); TreeWidgetItem("R1 220 Ω"); TreeWidgetItem("D1 LED"); TreeWidgetItem("S1 button").selected(); TreeWidgetItem("LDR1"); TreeWidgetItem("R2 10 kΩ")
      }
      TreeWidgetItem("Connections 9 / 10", hasChildren: true)
    }
  }
  .frame(maxHeight: .infinity)
  Label("Library")
  ListWidget { ListWidgetItem("Boards"); ListWidgetItem("Parts"); ListWidgetItem("Proto") }
} viewport: {
  VBoxLayout(spacing: 0) {
    ViewStrip { ViewSwitcher(view: "Board"); Spacer() }
    ZStack { BoardPicture(picture: "SCR-ELEC-05/layout.svg", height: 452) }.id("E7")
    VStack(alignment: .leading, spacing: 8) {
      HBoxLayout(spacing: 8) {
        Text("⚠").foregroundStyle(.orange)
        Label("Routed 9 of 10 connections · 0 jumpers · board 70 × 50 mm").bold().id("E1"); Callout(1)
        Spacer()
        PushButton("Try again").id("E4"); Callout(4)
        PushButton("Smaller board").id("E5"); Callout(5)
        ToolButton("✕")
      }
      HBoxLayout(spacing: 8) {
        Text("- - -").foregroundStyle(.blue)
        Label("5V has to cross D2.").id("E2"); Callout(2)
        HBoxLayout(spacing: 6) { PushButton("Make jumper"); PushButton("Add jumpers for the rest") }.id("E3"); Callout(3)
        Spacer()
      }
      Separator()
      HBoxLayout(spacing: 8) {
        Text("⚠").foregroundStyle(.red)
        Label("S1's GND trace crosses A0"); PushButton("Move S1 back"); PushButton("Re-route these two"); PushButton("Make a jumper")
        Callout(8)
        Spacer()
      }
      .id("E8")
      Separator()
      HBoxLayout(spacing: 8) { Text("⚠").foregroundStyle(.red); Label("Design check: 1 error"); PushButton("Show"); Callout(6); Spacer() }.id("E6")
    }
    .padding(10).frame(width: 904).background(.background).border(.separator).cornerRadius(5)
    Spacer()
  }
  .frame(width: 904, height: 682)
} right: {
  Label("S1 · button").bold()
  FormLayout {
    FormRow("X:") { LineEdit("13.7 mm") }
    FormRow("Y:") { LineEdit("−14 mm") }
    FormRow("Rotation:") { LineEdit("0°") }
    FormRow("Side:") { ComboBox(items: ["Top", "Bottom"], currentText: "Top") }
  }
  .padding(6)
  Spacer()
} history: {
  Step(label: "Netlist"); Step(label: "Breadboard"); Step(label: "Wires"); Step(label: "Promote"); Step(label: "Auto layout"); Step(label: "Move S1", state: "active")
  RollbackBar()
}
} states: {
  OtherState(when: "The card while the layout runs", width: 420) {
    HBoxLayout(spacing: 10) {
      VStack(alignment: .leading, spacing: 6) {
        Label("✓ Placing parts…"); Label("Routing 6 of 10").bold(); ProgressBar(value: 60)
      }
      .frame(maxWidth: .infinity).id("E9")
      Callout(9)
      PushButton("Stop")
    }
  }
}
```

**States.**

- state running: the board stays visible and the card shows E9
- state complete: all connections made → a green tick and "All 10 connections made"
- state partly done: some connections open → an amber mark, E2 and E3
- state stopped: Stop was pressed → "Stopped. The board is as it was."
- state no smaller board: → "No smaller board found. 70 × 50 mm is the smallest with these parts."
- state nothing can move: every part is placed → "All parts are placed, so only traces were laid out."
- state overlap: a chip stands beside each red hatch; the card lists them all

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Result line | the layout | "Routed 9 of 10 connections · 0 jumpers · board 70 × 50 mm" |
| Open connection | each one not made | "5V has to cross D2." ; hovering highlights the airwire and the trace in its way |
| Make jumper, Add jumpers for the rest | jumpers the layout worked out | a ghost shows each jumper; clicking adds it |
| Try again | — | lays the board out again from another starting arrangement |
| Smaller board | — | looks for a smaller outline that still fits the parts |
| Check line | the design check | "Design check passed", or the number of errors with Show |
| Fix chip | the overlap beside it | the first fix, for example "Move S1 back"; "more ▾" lists "Re-route these two" and "Make a jumper" |
| Overlap list | all open overlaps | in the card under the board: "S1's GND trace crosses A0" with the same three fixes |
| Progress | while the layout runs | "Placing parts…", "Routing 6 of 10", with Stop |

</div>

**Entry and exit.**

- entry: after promotion, and after Auto layout ▸ Selected parts or Whole board
- each action is one undo step; Ctrl+Z (⌘Z) brings back the board from before
- exit: the card can be closed, and is opened again from the Connections row in the tree

### SCR-ELEC-06 Wiring list { #scr-elec-06 }

**Kind:** — · **Use cases:** [UC-ELEC-06](#uc-elec-06) · **Status:** draft

**Purpose.** The wiring list is the record of what connects to what between ready-made modules, with a length for every wire. It is worked out from the circuit of the project, so nothing has to be kept in step by hand.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/elec"
@Screen(title: "camera-slider — HackCAD", id: "SCR-ELEC-06", device: .fit, chrome: "none")

WindowAndStates(title: "camera-slider — HackCAD") window: {
AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", units: "mm · 0.01", hint: "Click a pin, then where it goes, or choose a preset.") tools: {
  HBoxLayout(spacing: 0) { ToolButton("Model"); ToolButton("Motion"); ToolButton("Electronics", checked: true) }
  Separator()
  ToolButton("Place module"); ToolButton("Mounting plate"); ToolButton("Wiring", checked: true); ToolButton("Enclosure"); ToolButton("Pin map"); ToolButton("Design check")
} left: {
  Label("Model tree")
  TreeWidget {
    TreeWidgetItem("Rail") { ProcessChip(process: "CNC") }
    TreeWidgetItem("End plates (2)") { ProcessChip(process: "print") }
    TreeWidgetItem("Carriage") { ProcessChip(process: "print") }
    TreeWidgetItem("Motors (2)") { ProcessChip(process: "bought") }
    TreeWidgetItem("ESP32 DevKit") { ProcessChip(process: "bought") }
    TreeWidgetItem("TMC2209 × 2") { ProcessChip(process: "bought") }
    TreeWidgetItem("Buck 12 V to 5 V") { ProcessChip(process: "bought") }
    TreeWidgetItem("Limit switch") { ProcessChip(process: "bought") }
    TreeWidgetItem("Motor cable", expanded: true) { TreeWidgetItem("Cable chain") }
    TreeWidgetItem("Mounting plate") { ProcessChip(process: "print") }
  }
  .frame(maxHeight: .infinity)
  Label("Library")
  ListWidget { ListWidgetItem("Motion"); ListWidgetItem("Hardware"); ListWidgetItem("Electronics") }
} viewport: {
  VBoxLayout(spacing: 6) {
    BoardPicture(picture: "SCR-ELEC-06/slider.svg", height: 340).id("E4")
    VBoxLayout(spacing: 6) {
      HBoxLayout(spacing: 8) {
        Callout(1); Label("Wiring").bold(); Spacer()
        Label("7 connections · 2.9 m with spare").bold().id("E5"); Callout(5)
      }
      TableView(columns: ["From", "To", "Net", "Length", "With spare"], rows: [
        ["Slide motor", "Driver 1 OUT", "SLIDE", "0.45 m", "0.50 m"],
        ["Pan motor", "Driver 2 OUT", "PAN", "0.95 m · typed", "1.05 m"],
        ["Limit switch", "ESP32 GPIO 34", "HOME", "0.75 m", "0.83 m"],
        ["12 V jack", "Buck IN", "12V", "0.12 m", "0.13 m"],
        ["Buck OUT", "ESP32 5V", "5V", "0.10 m", "0.11 m"],
        ["Driver 1 STEP", "ESP32 GPIO 26", "SLIDE_STEP", "0.13 m", "0.14 m"],
        ["Driver 2 STEP", "ESP32 GPIO 27", "PAN_STEP", "0.13 m", "0.14 m"]
      ], selection: [1]).id("E1")
    }
    .padding(.horizontal, 8)
    Spacer()
  }
  .frame(width: 904, height: 682)
} right: {
  VBoxLayout(spacing: 9) {
    Label("Wiring").bold()
    HBoxLayout(spacing: 6) { Label("Preset:"); ComboBox(items: ["2-axis stepper controller", "Emulator controls"], currentText: "2-axis stepper controller").id("E2"); Callout(2) }
    HBoxLayout(spacing: 6) { PushButton("Paste pin list").id("E3"); Callout(3); Spacer() }
    CheckBox("Show wires", checked: true)
    Label("Pan motor to Driver 2 OUT").bold()
    HBoxLayout(spacing: 6) { Label("Length"); LineEdit("950").frame(width: 110).id("E7"); Text("typed").italic().frame(width: 40); Callout(7); Spacer() }
    HBoxLayout(spacing: 6) { PushButton("Work the length out"); Spacer() }
    HBoxLayout(spacing: 6) { PushButton("Delete connection"); Spacer() }
    Label("New connection").bold()
    HBoxLayout(spacing: 6) { Label("From").frame(width: 36); ComboBox(items: ["", "Limit switch C"], currentText: "") }
    HBoxLayout(spacing: 6) { Label("To").frame(width: 36); ComboBox(items: ["", "ESP32 GPIO 34"], currentText: "") }
    HBoxLayout(spacing: 6) { PushButton("Connect").disabled(); Spacer() }
    Spacer()
  }
  .padding(6)
} history: {
  Step(label: "Modules"); Step(label: "Mounting plate"); Step(label: "Wiring", state: "active")
  RollbackBar()
}
} states: {
  OtherState(when: "A preset lacks a part", width: 260) {
    VBoxLayout(spacing: 6) {
      Text("This preset needs 2 stepper drivers. The project has 1.")
      HBoxLayout { PushButton("Add from library"); Spacer() }
    }
  }
  OtherState(when: "The parts of the preset are there now", width: 260) {
    VBoxLayout(spacing: 6) { Text("All parts of the preset are there now."); HBoxLayout { PushButton("Connect them"); Spacer() } }
  }
  OtherState(when: "Several pins at one place", width: 150) { Label("Which pin?"); Label("GPIO 8"); Label("GPIO 9") }
  OtherState(when: "A pin list was pasted", width: 560) {
    VBoxLayout(spacing: 6) {
      TableView(columns: ["Line", "From", "To", "Net", "Result"], rows: [
        ["1", "U1 GPIO 4", "U2 AIN1", "", "Good"],
        ["2", "U1 GPIO 5", "U2 AIN2", "", "Good"],
        ["3", "ESP23 GPIO 8", "LS1 DIN", "", "No part called ESP23. Did you mean ESP32?"]
      ])
      HBoxLayout { Spacer(); PushButton("Cancel"); PushButton("Add 2 connections") }
    }
  }
  OtherState(when: "One end moves", width: 260) {
    VBoxLayout(spacing: 6) {
      Text("The pan motor moves. How does its cable travel?")
      HBoxLayout(spacing: 6) {
        VBoxLayout(spacing: 7) {
          HBoxLayout(spacing: 6) { Label("Thickness").frame(width: 90); LineEdit("6 mm").frame(width: 90) }
          HBoxLayout(spacing: 6) { Label("Smallest bend").frame(width: 90); LineEdit("25 mm").frame(width: 90) }
          HBoxLayout(spacing: 6) { PushButton("Free cable"); PushButton("Cable chain") }
          HBoxLayout { PushButton("Add point"); Spacer() }
        }.id("E6")
        Callout(6); Spacer()
      }
    }
  }
}
```

**States.**

- state empty: → "Click a pin, then where it goes, or choose a preset."
- state preset incomplete: a part the preset needs is missing → "This preset needs 2 stepper drivers. The project has 1." with Add from library, and with Connect them once the part is there
- state paste problems: → good lines are ticked, bad ones are listed with a reason: "Line 3: no part called ESP23. Did you mean ESP32?"
- state end moves: → "The pan motor moves. How does its cable travel?" with the two choices of E6

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Connection rows | the connections of the circuit that no board makes | from, to, net, length and "with spare" |
| Preset | "2-axis stepper controller", "Emulator controls" | wires the parts it recognises in one step |
| Paste pin list | the clipboard, or a text box | shows what will be added before it is added |
| Wires in the model | — | thin lines in the net's colour, along the body that both parts are on or straight; the check box Show wires hides them |
| Total | all rows | "7 connections · 2.9 m with spare", and how many have no length |
| Cable path | the chosen connection, or the first cable that a joint moves | "Free cable", "Cable chain"; asked for when one end moves, with Thickness, Smallest bend and the points that the cable goes through |
| Length field | the routed length | typing a value replaces it and marks it "typed", until Work the length out measures it again |

</div>

**Entry and exit.**

- entry: Wiring in the Electronics tools
- click a pin on a module, then another pin; the row is added; where parts have several pins at one place, a list asks which; Esc drops the first pin, and Esc again ends the tool
- a row can be deleted with Delete connection or the Delete key; hovering or choosing a row highlights its wire
- exit: the rows appear in the parts list by colour with 10% spare, and in `wiring-list.csv` of the export by process

### SCR-ELEC-07 Pin map { #scr-elec-07 }

**Kind:** — · **Use cases:** [UC-ELEC-06](#uc-elec-06) · **Status:** draft

**Purpose.** The pin map says which controller pin each part uses. Presets fill it for common set-ups, so nobody has to know GPIO, ADC or I²C to get started. What a pin can do is copied from the maker's papers of the board; what they do not say is left out.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/elec"
@Screen(title: "pocket-arcade — HackCAD", id: "SCR-ELEC-07", device: .fit, chrome: "none")

WindowAndStates(title: "pocket-arcade — HackCAD") window: {
AppWindow(type: "Electronics", units: "mm · 0.01", selected: "22 to route", hint: "Choose a pin in the table, then what it is wired to, or choose a preset.") tools: {
  ToolSets()
  Separator()
  ToolButton("Board"); ToolButton("Place part"); ToolButton("Wiring"); ToolButton("Pin map", checked: true); ToolButton("Route"); ToolButton("Make jumper"); ToolButton("Auto layout ▾"); ToolButton("Design check"); ToolButton("Board to 3D")
} left: {
  Label("Model tree")
  TreeWidget {
    TreeWidgetItem("Netlist")
    TreeWidgetItem("Controller board", expanded: true) {
      ProcessChip(process: "CNC")
      TreeWidgetItem("Controls (10)").selected()
      TreeWidgetItem("Thumbstick")
      TreeWidgetItem("ADC") { ProcessChip(process: "bought") }
      TreeWidgetItem("Pi Zero 2 W") { ProcessChip(process: "bought") }
      TreeWidgetItem("USB-C charger")
      TreeWidgetItem("microSD socket")
      TreeWidgetItem("Power switch")
      TreeWidgetItem("Connections 0 / 22", hasChildren: true)
    }
  }
  .frame(maxHeight: .infinity)
  Label("Library")
  ListWidget { ListWidgetItem("Boards"); ListWidgetItem("Controls"); ListWidgetItem("Power") }
} viewport: {
  VBoxLayout(spacing: 4) {
    ViewStrip { ViewSwitcher(view: "Board"); Spacer() }
    BoardPicture(picture: "SCR-ELEC-07/controls.svg", height: 330, cube: false)
    HBoxLayout(alignment: .top, spacing: 8) {
      VBoxLayout(spacing: 4) { Callout(1) }
      TableView(columns: ["Pin", "What it can do", "Wired to", "Name in code"], rows: [
        ["GPIO 5", "digital", "D-pad up", "DPAD_UP"],
        ["GPIO 6", "digital", "D-pad down", "DPAD_DOWN"],
        ["GPIO 13", "digital", "D-pad left", "DPAD_LEFT"],
        ["GPIO 19", "digital", "D-pad right", "DPAD_RIGHT"],
        ["GPIO 26", "digital", "A", "BTN_A"],
        ["GPIO 21", "digital", "B", "BTN_B"],
        ["GPIO 20", "digital", "X", "BTN_X"],
        ["GPIO 16", "digital", "Y", "BTN_Y"],
        ["GPIO 12", "digital", "Start", "BTN_START"],
        ["GPIO 7", "digital", "Select", "BTN_SELECT"],
        ["GPIO 2", "digital, I²C data", "ADC SDA", "ADC_SDA"],
        ["GPIO 3", "digital, I²C clock", "ADC SCL", "ADC_SCL"]
      ], selection: [0]).frame(maxWidth: .infinity).id("E1")
    }
    .padding(.horizontal, 6)
    Spacer()
  }
  .frame(width: 904, height: 682)
} right: {
  VBoxLayout(spacing: 9) {
    Label("Pin map").bold()
    HBoxLayout(spacing: 6) { Label("Preset:"); ComboBox(items: ["2-axis stepper controller", "Emulator controls"], currentText: "Emulator controls").id("E2"); Callout(2) }
    HBoxLayout(spacing: 6) { Label("22 to route").bold().id("E4"); Callout(4); Spacer() }
    Separator()
    HBoxLayout(alignment: .top, spacing: 6) {
      VStack(alignment: .leading, spacing: 8) {
        Text("An ADC was added for the stick and connected over I²C.")
        HStack { PushButton("Undo"); Spacer() }
      }
      .padding(8).frame(maxWidth: .infinity).border(.blue).cornerRadius(4).id("E3")
      Callout(3)
    }
    Separator()
    Label("GPIO 5").bold()
    HBoxLayout(spacing: 6) { Label("Wired to"); ComboBox(items: ["D-pad up"], currentText: "D-pad up") }
    HBoxLayout(spacing: 6) { Label("Name in code").frame(width: 84); LineEdit("DPAD_UP").id("E6"); Callout(6) }
    Label("Connect a part").bold()
    HBoxLayout(spacing: 6) { Label("Part").frame(width: 52); ComboBox(items: ["Choose a pin", "Thumbstick VR1"], currentText: "Choose a pin") }
    HBoxLayout(spacing: 6) { Label("Goes to").frame(width: 52); ComboBox(items: [""], currentText: "") }
    HBoxLayout(spacing: 6) { PushButton("Connect").disabled(); Spacer() }
    HBoxLayout(spacing: 6) { PushButton("Export as Arduino header").id("E5"); Callout(5); Spacer() }
    Text("pocket-arcade_pins.h").foregroundStyle(.secondary)
    Spacer()
  }
  .padding(6)
} history: {
  Step(label: "Board outline"); Step(label: "Controls"); Step(label: "Pi and power"); Step(label: "Pin map", state: "active")
  RollbackBar()
}
} states: {
  OtherState(when: "No controller", width: 260) { Text("Place a controller first, for example an ESP32 DevKit.") }
  OtherState(when: "Several controllers", width: 260) { HBoxLayout { Label("Controller"); ComboBox(items: ["U1", "U2"], currentText: "U1") } }
  OtherState(when: "No free analog pin for a part", width: 260) {
    VBoxLayout(spacing: 6) { Text("No free analog pin · add an ADC"); HBoxLayout { PushButton("Add"); Spacer() } }
  }
  OtherState(when: "Two names are equal", width: 420) {
    TableView(columns: ["Pin", "What it can do", "Wired to", "Name in code"], rows: [
      ["D2", "digital", "S1 pin 1", "LAMP"], ["D9", "digital, PWM", "D1 anode", "LAMP"]
    ]).foregroundStyle(.red)
  }
}
```

**States.**

- state no controller: → "Place a controller first, for example an ESP32 DevKit."
- state pin in use: → the lists offer only pins that are free, so a pin is not given twice here; an assignment that names it all the same is refused with "GPIO 8 is already used by LS1 DIN (LED strip)." and the free pins that fit; a wire drawn in Wiring may join a pin in use, and the row then shows the first part "and 1 more"
- state pin cannot do it: → "GPIO 34 is input only. D1 (LED, red, 5 mm) needs an output." and the pin is not assigned; the lists offer pins that fit only, so this is said in Wiring and for a pasted line
- state no free pin: → "No free analog pin · add an ADC" with Add
- state names clash: two names in code are equal → both are red, and export is disabled

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Pin table | the controller's pins | pin, what it can do ("digital", "analog", "I²C data"), what it is wired to, and its name in code |
| Preset | "2-axis stepper controller", "Emulator controls" | fills the table in one step as soon as it is chosen; every pin can still be changed |
| Converter note | added analog parts | "An ADC was added for the stick and connected over I²C." with Undo |
| To route | connections not yet made | "22 to route"; the same count as the status bar |
| Export as Arduino header | — | saves `<project>_pins.h` |
| Name in code | made from the part's name | can be edited; capital letters, digits and _ |

</div>

**Entry and exit.**

- entry: Pin map in the Electronics tools
- pick a pin from a list of pins that fit, from both sides: Wired to for the chosen pin of the controller, Goes to for the chosen pin of a part
- exit: changes go to the netlist at once

### SCR-ELEC-08 Build sheet { #scr-elec-08 }

**Kind:** — · **Use cases:** [UC-ELEC-10](#uc-elec-10) · **Status:** draft

**Purpose.** The build sheet is the paper for the soldering bench. It shows the board at true size from both sides, with the lists and the order needed to build it.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/elec"
@Screen(title: "night-light — HackCAD", id: "SCR-ELEC-08", device: .fit, chrome: "none")

struct SheetLine: View {
  var a: String
  var b: String
  var c: String = ""
  var body: some View {
    HStack(spacing: 6) { Text(a).font(.caption).foregroundStyle(.black).frame(width: 46, alignment: .leading); Text(b).font(.caption).foregroundStyle(.black); Spacer(); Text(c).font(.caption).foregroundStyle(.black) }
  }
}
struct SheetHead: View {
  var text: String
  var body: some View { Text(text).bold().foregroundStyle(.black) }
}

WindowAndStates(title: "night-light — HackCAD") window: {
AppWindow(type: "Electronics", units: "mm · 0.01", selected: "Build sheet", hint: "The sheet always shows the current layout") tools: {
  ToolSets()
  Separator()
  ToolButton("Back to the board")
  Separator()
  ToolButton("Board"); ToolButton("Place part"); ToolButton("Route"); ToolButton("Make jumper"); ToolButton("Auto layout ▾"); ToolButton("Design check"); ToolButton("Build sheet", checked: true); ToolButton("Board to 3D")
} left: {
  Label("Model tree")
  TreeWidget {
    TreeWidgetItem("Netlist")
    TreeWidgetItem("Breadboard layout", hasChildren: true)
    TreeWidgetItem("Milled board", expanded: true) {
      ProcessChip(process: "CNC")
      TreeWidgetItem("Parts × 6", hasChildren: true)
      TreeWidgetItem("Connections 10 / 10", hasChildren: true)
      TreeWidgetItem("J1 jumper")
    }
  }
  .frame(maxHeight: .infinity)
  Label("Library")
  ListWidget { ListWidgetItem("Boards"); ListWidgetItem("Parts"); ListWidgetItem("Proto") }
} viewport: {
  VStack(spacing: 0) {
    Spacer()
    VStack(alignment: .leading, spacing: 12) {
      HStack { Text("Build sheet · night-light · 1:1 on Letter").bold().foregroundStyle(.black); Spacer() }
      HStack(alignment: .top, spacing: 18) {
        VStack(alignment: .leading, spacing: 4) {
          HStack(spacing: 6) { Callout(1); SheetHead(text: "Top") }
          Image("SCR-ELEC-08/top.svg").resizable().frame(width: 220, height: 158).id("E1")
        }
        VStack(alignment: .leading, spacing: 4) {
          HStack(spacing: 6) { Callout(2); SheetHead(text: "Underside: what you see while soldering") }
          Image("SCR-ELEC-08/underside.svg").resizable().frame(width: 220, height: 158).id("E2")
        }
        .frame(width: 290)
        VStack(alignment: .leading, spacing: 6) {
          HStack(spacing: 6) { Callout(8); Text("Measure this line: it must be 50 mm.").font(.caption).foregroundStyle(.black) }
          VStack(spacing: 0) {
            Rectangle().fill(.black).frame(width: 154, height: 4)
            HStack { Text("0").font(.caption).foregroundStyle(.black); Spacer(); Text("50 mm").font(.caption).foregroundStyle(.black) }
          }
          .frame(width: 154).id("E8")
        }
        Spacer()
      }
      Divider()
      HStack(alignment: .top, spacing: 26) {
        VStack(alignment: .leading, spacing: 5) {
          HStack(spacing: 6) { Callout(3); SheetHead(text: "Assembly order (low parts first)") }
          VStack(alignment: .leading, spacing: 5) {
            SheetLine(a: "1  J1", b: "5V jumper", c: "0.3 in, red")
            SheetLine(a: "2  U1", b: "2 × 15 female headers", c: "for the Nano")
            SheetLine(a: "3  R1", b: "220 Ω", c: "red-red-brown")
            SheetLine(a: "4  R2", b: "10 kΩ", c: "brown-black-orange")
            SheetLine(a: "5  D1", b: "LED 5 mm red", c: "long leg to R1")
            SheetLine(a: "6  S1", b: "Tactile 6 mm")
            SheetLine(a: "7  LDR1", b: "GL5528")
          }
          .id("E3")
        }
        .frame(width: 330)
        VStack(alignment: .leading, spacing: 14) {
          VStack(alignment: .leading, spacing: 5) {
            HStack(spacing: 6) { Callout(4); SheetHead(text: "Jumpers") }
            VStack { SheetLine(a: "J1", b: "0.3 in · 7.6 mm", c: "red") }.id("E4")
          }
          VStack(alignment: .leading, spacing: 5) {
            HStack(spacing: 6) { Callout(6); SheetHead(text: "Drill sizes") }
            VStack(alignment: .leading, spacing: 5) {
              Text("12 × 0.9 mm · parts and jumpers").font(.caption).foregroundStyle(.black)
              Text("30 × 1.0 mm · headers").font(.caption).foregroundStyle(.black)
              Text("4 × 3.2 mm · mounting").font(.caption).foregroundStyle(.black)
            }
            .id("E6")
          }
        }
        .frame(width: 210)
        VStack(alignment: .leading, spacing: 5) {
          HStack(spacing: 6) { Callout(7); SheetHead(text: "Bought parts") }
          VStack(alignment: .leading, spacing: 5) {
            SheetLine(a: "1", b: "Arduino Nano")
            SheetLine(a: "2", b: "15-pin female header")
            SheetLine(a: "1", b: "Resistor", c: "220 Ω")
            SheetLine(a: "1", b: "Resistor", c: "10 kΩ")
            SheetLine(a: "1", b: "LED 5 mm", c: "red")
            SheetLine(a: "1", b: "Tactile switch", c: "6 mm")
            SheetLine(a: "1", b: "Photoresistor", c: "GL5528")
          }
          .id("E7")
        }
        .frame(width: 200)
      }
      Spacer()
    }
    .padding(24).frame(width: 860, height: 660).background(.white).border(.separator)
    Spacer()
  }
  .frame(width: 904, height: 682)
} right: {
  VBoxLayout(spacing: 10) {
    Label("Build sheet").bold()
    HBoxLayout(spacing: 6) { Label("Paper:"); ComboBox(items: ["Letter", "A4"], currentText: "Letter").id("E9"); Callout(9) }
    Label("1 page")
    HBoxLayout(spacing: 6) { PushButton("Print at 1:1", default: true).id("E10"); Callout(10); Spacer() }
    HBoxLayout(spacing: 6) { PushButton("Save as PDF").id("E11"); Callout(11); Spacer() }
    Spacer()
  }
  .padding(6)
} history: {
  Step(label: "Netlist"); Step(label: "Breadboard"); Step(label: "Promote"); Step(label: "Auto layout"); Step(label: "J1")
  RollbackBar()
}
} states: {
  OtherState(when: "One more list on the sheet of a stripboard", width: 330) {
    HBoxLayout(alignment: .top, spacing: 8) {
      Callout(5)
      VStack(alignment: .leading, spacing: 4) { Text("Strip cuts").bold(); Text("c12 · d12 · e12 · f12") }.id("E5")
      Spacer()
    }
  }
}
```

**States.**

- state unfinished: connections are still open → amber line "2 connections are not made yet." on the screen and on the sheet
- state does not fit the paper: → the view is split over pages with overlap marks, and the panel says how many pages
- state no jumpers or cuts: → that list is left out

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Top view | the layout | at 1:1, with designators and wires |
| Underside view | the top view mirrored left to right | labelled "Underside: what you see while soldering" |
| Assembly order | the parts, low ones first | numbered, with value and holes |
| Jumper list | each jumper or wire | name, length in inches and mm, colour |
| Strip cuts | each cut | hole name; only on stripboard |
| Drill sizes | holes grouped by diameter | "12 × 0.9 mm · parts and jumpers", "30 × 1.0 mm · headers" |
| Bought parts | from the netlist | quantity, part and value |
| Scale bar | 50 mm | "Measure this line: it must be 50 mm." |
| Paper | "Letter", "A4" | default from the space's profile |
| Print at 1:1 | — | prints without scaling; the system print dialog opens at 100% |
| Save as PDF | — | the same pages as a file |

</div>

**Entry and exit.**

- entry: Build sheet in the Electronics toolbar or a board's right-click menu
- exit: Back to the board; the sheet always shows the current layout

### SCR-ELEC-09 Electronics design check { #scr-elec-09 }

**Kind:** — · **Use cases:** [UC-ELEC-06](#uc-elec-06), [UC-ELEC-07](#uc-elec-07) · **Status:** draft

**Purpose.** Design check looks at the project's electronics for things that could hurt somebody or will not fit. Every finding is one plain sentence that can be clicked. The check helps to find mistakes; it does not certify a machine, and it says what it did not look at.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/elec"
@Screen(title: "mill-stand — HackCAD", id: "SCR-ELEC-09", device: .fit, chrome: "none")

WindowAndStates(title: "mill-stand — HackCAD") window: {
AppWindow(type: "Woodworking", units: "in · 1/32 · stock: 3/4 in birch plywood", selected: "Display cable selected", hint: "Click a finding to select the part and zoom to it") tools: {
  ToolSets()
  Separator()
  ToolButton("Place module"); ToolButton("Mounting plate"); ToolButton("Wiring"); ToolButton("Pin map"); ToolButton("Enclosure"); ToolButton("Design check", checked: true)
} left: {
  Label("Model tree")
  TreeWidget {
    TreeWidgetItem("Cabinet") { ProcessChip(process: "cut") }
    TreeWidgetItem("Pod", expanded: true) {
      ProcessChip(process: "cut")
      TreeWidgetItem("Pod face") { ProcessChip(process: "laser") }
      TreeWidgetItem("Controls (6)") { ProcessChip(process: "bought") }
      TreeWidgetItem("ESP32 DevKit") { ProcessChip(process: "bought") }
      TreeWidgetItem("Relay module") { ProcessChip(process: "bought") }
      TreeWidgetItem("Display cable") { ProcessChip(process: "bought", on: true) }.selected()
    }
    TreeWidgetItem("Wiring (6)")
  }
  .frame(maxHeight: .infinity)
  Label("Library")
  ListWidget { ListWidgetItem("Lumber"); ListWidgetItem("Hardware"); ListWidgetItem("Electronics") }
} viewport: {
  BoardPicture(picture: "SCR-ELEC-09/pod.svg", height: 648, face: "shared/cube.svg").frame(height: 682)
} right: {
  VBoxLayout(spacing: 9) {
    HBoxLayout { Label("Design check").bold(); Callout(1); Spacer() }
    VBoxLayout(spacing: 9) {
      HBoxLayout(spacing: 5) { Finding(level: "Error", line: "Display cable bends to 8 mm. It needs at least 12 mm.", selected: true).id("E4"); Callout(4) }
      HBoxLayout(spacing: 5) { Finding(level: "OK", line: "The E-stop breaks the mill's power through the relay.").id("E2"); Callout(2) }
      HBoxLayout(spacing: 5) {
        VBoxLayout(spacing: 9) {
          Finding(level: "OK", line: "3 mm clear around every part (ESP32 DevKit)")
          Finding(level: "OK", line: "USB port lines up with the side hole (ESP32 DevKit)")
        }
        .id("E5")
        Callout(5)
      }
    }
    .id("E1")
    Text("1 problem found.")
    HBoxLayout(spacing: 5) {
      Text("This check helps you to find mistakes. It does not certify a machine. Not checked: a short circuit, a wrong voltage on a pin and what a wire can carry; whether the E-stop stays pressed in; the first bit of a cable at each plug.").frame(maxWidth: .infinity).id("E7")
      Callout(7)
    }
    Spacer()
    HBoxLayout { Spacer(); PushButton("Close") }
  }
  .padding(6)
} history: {
  Step(label: "Controls"); Step(label: "Layout"); Step(label: "Labels"); Step(label: "Wiring")
  RollbackBar()
}
} states: {
  OtherState(when: "In a project with a battery (pocket-arcade)", width: 330) {
    HBoxLayout(spacing: 8) {
      VBoxLayout(spacing: 8) {
        Finding(level: "Warning", line: "Battery: 1 of 3 points confirmed")
        CheckBox("Protected cell", checked: true); CheckBox("Fuse fitted"); CheckBox("No sharp edges near the pocket")
      }
      .id("E3")
      Callout(3)
    }
  }
  OtherState(when: "In a project with a moving cable (camera-slider)", width: 330) {
    HBoxLayout(spacing: 8) {
      VBoxLayout(spacing: 6) {
        Finding(level: "OK", line: "Motor cable is in a cable chain: 360 mm long, 36 links, bent to 28 mm, for 500 mm of travel.")
      }
      .id("E6")
      Callout(6)
    }
  }
  OtherState(when: "When the circuit has a motor and no E-stop", width: 330) {
    Finding(level: "Not checked", line: "There is no E-stop in the circuit, so nothing breaks the power of the mill motor in an emergency.")
  }
  OtherState(when: "When something changed since the check", width: 330) {
    Text("Out of date: something changed since this check.")
    HBoxLayout { PushButton("Run again"); Spacer(); PushButton("Close") }
  }
  OtherState(when: "When the E-stop is wired to a pin only", width: 330) {
    Finding(level: "Error", line: "The E-stop only tells the ESP32. It must cut motor power itself, or through a relay.")
  }
}
```

**States.**

- state not run: → the check runs as soon as Design check is clicked, so this state is not shown
- state all clear: → "No problems found.", followed by how many things could not be checked
- state checklist open: a battery is not confirmed → amber "Battery: 1 of 3 points confirmed"
- state out of date: the project changed since the check → "Out of date: something changed since this check." with "Run again"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Result list | the last check | errors (red), warnings (amber), what was not checked, and passes (green), each with one sentence and the name of the module |
| E-stop row | each emergency stop | "The E-stop breaks the mill's power through the relay." or "It must cut motor power itself, or through a relay."; without an emergency stop the row reads "Not checked" |
| Battery checklist | each battery | "Protected cell", "Fuse fitted", "No sharp edges near the pocket", each to be ticked |
| Cable row | each cable | a bend that is too tight with both radii, a part that the cable goes through, and what is missing to check it |
| Clearance row | each module inside a body, and each of its ports | "3 mm clear around every part" and "USB port lines up with the side hole"; an error "Touches a part or cuts into it"; warnings for a gap that is too small, a port off the middle of its hole by more than 1 mm, and a wall without a hole before a port. A module that is in no case reads "Not checked" |
| Cable chain | the moving cable | length, links, bend radius and the travel it covers |
| Limits | the last check | "This check helps you to find mistakes. It does not certify a machine.", and what was not looked at |

</div>

**Entry and exit.**

- entry: Design check in the Electronics tools with the 3D view open and a module, a circuit or a battery in the project; with a board open the same tool checks the board (SCR-ELEC-03)
- clicking a row selects the module and zooms to the place
- ticking a battery point records it in the project; changing the battery clears the ticks

## UX requirements

### UXR-ELEC-001 One selection in every view { #uxr-elec-001 }

The three views show one circuit, so a selection belongs to the circuit and not to a view.

| | Statement |
|---|---|
| C1 | Selecting a part, net or connection in one electronics view MUST highlight it in every other open view and in the model tree. |
| C2 | A selection that a view does not contain MUST be shown as missing in that view's panel ("R1 is not on this board") rather than ignored. |
| V1 | With the board and schematic side by side, a click on R1 in either shows it highlighted in both and in the tree. |

### UXR-ELEC-002 Colours and marks on boards { #uxr-elec-002 }

About one in twelve men cannot tell red from green reliably, and holes are small. Shape carries the meaning and colour supports it.

| | Statement |
|---|---|
| C1 | Every state on a board MUST differ in shape as well as colour: a good hole has a tick, a bad hole a cross, an airwire is dashed, an overlap is hatched, a free part is a dashed outline with the tag "free". |
| C2 | Blue MUST be used for airwires, free parts and the next connection, red only for what will not work, amber for warnings, and violet for references and linked boards. |
| C3 | Wires on a supply net MUST be red, wires on ground black, and other nets take colours from a palette that contains neither. |
| V1 | In a greyscale capture, good and bad holes, airwires, traces and overlaps can still be told apart. |

### UXR-ELEC-003 Say what is wrong and what to do { #uxr-elec-003 }

The tutorial review found that the red ghost before dropping and the card that explains a stuck connection worked best. All messages in this area follow that pattern.

| | Statement |
|---|---|
| C1 | A refusal or warning MUST name the part or net and give the reason in one sentence, without error codes. |
| C2 | Where a fix exists, at least one MUST be offered next to the message or next to the problem itself. |
| C3 | A problem that can be known before a part is dropped or a file is written MUST be shown before that moment. |
| V1 | Every message in the design of this area names a part, net, size or file, and those with a fix have a button for it. |

### UXR-ELEC-004 The underside is always marked and mirrored { #uxr-elec-004 }

Soldering the mirrored wrong pad is a common mistake. The label and the mirrored view match what the member sees with the board turned over.

| | Statement |
|---|---|
| C1 | Any view of the copper or solder side from below MUST be mirrored left to right and labelled "Underside (flipped on X)". |
| C2 | Text, designators and hole names in an underside view MUST stay readable, not mirrored. |
| V1 | With the underside shown, column 1 is at the right and its label reads normally. |
