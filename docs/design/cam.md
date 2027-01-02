# CAM workspace

## Use cases

### UC-CAM-01 Set up and simulate a two-sided job { #uc-cam-01 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-CAM-01](#scr-cam-01), [DLG-CAM-01](#dlg-cam-01), [SCR-CAM-02](#scr-cam-02), [SCR-CAM-06](#scr-cam-06), [DLG-CAM-02](#dlg-cam-02), [SCR-CAM-03](#scr-cam-03) | [FL-CAM-03](#fl-cam-03) |

**Serves.** [F-CAM-1](../definition/features/cam.md#f-cam-1-jobs-setups-and-two-sided-flips), [F-CAM-2](../definition/features/cam.md#f-cam-2-25d-operations), [F-CAM-3](../definition/features/cam.md#f-cam-3-tool-library-feeds-and-speeds), [F-CAM-4](../definition/features/cam.md#f-cam-4-toolpath-and-stock-simulation) · **Satisfies.** F-CAM-1.AC1, F-CAM-1.AC2, F-CAM-1.AC4, F-CAM-1.AC6, F-CAM-2.AC1, F-CAM-2.AC2, F-CAM-2.AC5, F-CAM-3.AC1, F-CAM-3.AC2, F-CAM-3.AC3, F-CAM-4.AC1

**Goal.** Turn a model with pockets, text and holes into a simulated two-sided job (SRC-15's UC-16).

**Preconditions.**

1. The model has machining features, and a ready machine profile exists.

**Trigger.** The member clicks the CAM tab, or selects a face in Model and switches to CAM.

**Main success scenario.**

1. The empty CAM workspace (SCR-CAM-01) offers Job setup; the member clicks it.
2. In Job setup (DLG-CAM-01) the member picks the machine, the stock and the zero, sees that the blank fits, and clicks Create job.
3. Setup A appears with one operation per machining feature; the member opens each one (SCR-CAM-02), reads the recommended bit and its reason, and clicks Use this tool.
4. The member clicks Add setup and chooses On X axis (DLG-CAM-02), watches the flip and sees that the pin holes line up.
5. The member clicks Simulate and watches the cut (SCR-CAM-03).
6. The panel reads 0 warnings for both setups, and Post G-code becomes available.

**Alternatives and exceptions.**

- **2a** the blank is larger than the machine's travel → the size line turns red with both sizes, and Create job is unavailable.
- **3a** the space has no suitable bit → an amber card offers the substitute with its consequence, or Add bit.
- **4a** a pin hole does not return to its place → the check names the pin and the distance, and offers Put pins on the axis.
- **5a** the simulation has findings → each is listed; clicking one jumps to the move and selects the operation.
- **6a** the model is edited afterwards → toolpaths refresh, the result is marked out of date, and Simulate is offered again.
- **4b** the member uses other CAM software → Export side saves DXF or SVG for the chosen setup.

**Postconditions and record.** A job with two setups, a current clean simulation and a run time for each is stored in the project.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-CAM-02 Carve a relief { #uc-cam-02 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-CAM-01](#scr-cam-01), [DLG-CAM-05](#dlg-cam-05), [SCR-CAM-02](#scr-cam-02), [SCR-CAM-03](#scr-cam-03) | [FL-CAM-04](#fl-cam-04) |

**Serves.** [F-CAM-7](../definition/features/cam.md#f-cam-7-relief-from-depth-maps) · **Satisfies.** F-CAM-7.AC1, F-CAM-7.AC2, F-CAM-7.AC3, F-CAM-7.AC4

**Goal.** Carve a grayscale picture or a sculpted model (SRC-15's UC-17).

**Preconditions.**

1. A job exists, and the member has an image, a model or an imported mesh.

**Trigger.** The member clicks Relief in the CAM toolbar.

**Main success scenario.**

1. In the Relief dialog (DLG-CAM-05) the member picks an image, or From a model.
2. The member sets width, maximum depth, base, which shade is high and smoothing while the preview follows.
3. The member clicks Create relief; a relief body appears, with a Relief rough and a Relief finish operation.
4. The member reads the recommended finishing bit and the marked places that it cannot reach (SCR-CAM-02).
5. The calculation runs in the background with its progress shown; the member simulates when it ends (SCR-CAM-03).

**Alternatives and exceptions.**

- **1a** the file is not an image that can be read → the dialog names the formats it accepts, and nothing is created.
- **4a** detail is finer than the bit → Use a smaller bit offers the next smaller tapered ball the space owns.
- **5a** the member cancels → the operations stay, marked as not calculated.

**Postconditions and record.** A relief body and two operations are stored; the carved result has been seen at the bit's true resolution.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-CAM-03 Mill a circuit board { #uc-cam-03 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-CAM-05](#scr-cam-05), [DLG-CAM-06](#dlg-cam-06), [SCR-CAM-03](#scr-cam-03), [DLG-CAM-03](#dlg-cam-03) | [FL-CAM-05](#fl-cam-05) |

**Serves.** [F-CAM-8](../definition/features/cam.md#f-cam-8-pcb-isolation-milling), [F-CAM-6](../definition/features/cam.md#f-cam-6-machine-setup-and-air-cut) (S3) · **Satisfies.** F-CAM-8.AC1, F-CAM-8.AC2, F-CAM-8.AC3, F-CAM-8.AC4, F-CAM-8.AC5, F-CAM-6.AC5

**Goal.** Go from a board to a checked board-milling job (SRC-15's UC-18).

**Preconditions.**

1. A board designed in HackCAD exists, or copper, hole and outline layers as SVG or DXF.

**Trigger.** The member clicks Mill this board on the board, or Import copper layers in the CAM workspace.

**Main success scenario.**

1. CAM opens with the space's desktop CNC and copper-clad stock chosen (SCR-CAM-05).
2. The member reviews the operations: isolation, one drill pass per hole size, and the outline last; a double-sided board also has the flip with pins.
3. The member turns on Height map and probes or touches off the grid points (DLG-CAM-06).
4. The member simulates each side (SCR-CAM-03) and posts (DLG-CAM-03).

**Alternatives and exceptions.**

- **2a** a gap is narrower than the bit's cut → it is marked on the board, with Use a finer bit and Go to the board.
- **2b** two nets touch → the job says which, and it cannot be posted until the board is fixed.
- **3a** the machine has no probe → the manual Z-touch steps are shown instead.
- **4a** the machine profile is not complete → posting lists what is missing and opens the machine setup.
- **1a** an imported layer has an open outline → the layer is named and the gap is marked.

**Postconditions and record.** A job linked to the board is stored, with one file per side on a machine that changes bits during a job.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-CAM-04 Set up an unknown machine { #uc-cam-04 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [DLG-CAM-04](#dlg-cam-04) | [FL-CAM-02](#fl-cam-02) |

**Serves.** [F-CAM-6](../definition/features/cam.md#f-cam-6-machine-setup-and-air-cut) · **Satisfies.** F-CAM-6.AC1, F-CAM-6.AC2, F-CAM-6.AC3, F-CAM-6.AC4

**Goal.** Make a trusted profile for a machine with unknown specifications (SRC-15's UC-19).

**Preconditions.**

1. The member can jog the machine and read its position.

**Trigger.** The member chooses New machine in Job setup, or Finish setup on an incomplete profile.

**Main success scenario.**

1. The member starts from the generic template or copies a known machine (DLG-CAM-04).
2. The member enters travel with the help of the jog guide, then maximum feeds, spindle range and spindle control.
3. The member chooses how bits are changed, how Z is measured again afterwards, and whether there is a probe.
4. The member saves the air-cut test, runs it, and ticks what the machine did.
5. The member clicks Save to space library.

**Alternatives and exceptions.**

- **2a** a travel value is empty or zero → Next stays unavailable and the field says what to measure.
- **4a** an axis moved the wrong way → the wizard flips that axis and offers the test again.
- **4b** the square measured wrong by 5% or less → the wizard corrects that axis's scale and offers the test again.
- **4c** the square measured wrong by more than 5% → the wizard says that the units are probably wrong and goes back to units.
- **3a** the bit-change commands are not known → the profile is saved as Not ready and cannot post.

**Postconditions and record.** The profile is saved with who confirmed it and when; it is Ready only if every required value is present and the test passed.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-CAM-05 Post a job and try it in air { #uc-cam-05 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-CAM-03](#scr-cam-03), [DLG-CAM-03](#dlg-cam-03), [SCR-CAM-04](#scr-cam-04) | [FL-CAM-01](#fl-cam-01) |

**Serves.** [F-CAM-5](../definition/features/cam.md#f-cam-5-safe-g-code-posting) · **Satisfies.** F-CAM-5.AC1, F-CAM-5.AC2, F-CAM-5.AC3, F-CAM-5.AC4, F-CAM-5.AC5, F-CAM-5.AC6, F-CAM-5.AC7

**Goal.** Get files that are safe to take to the machine, and try them in air first.

**Preconditions.**

1. The job has been simulated.

**Trigger.** The member clicks Post G-code.

**Main success scenario.**

1. The Post dialog (DLG-CAM-03) lists the files, what each starts with, and Dry run, which is on for a first job.
2. The member clicks Save files; all files of the post are written to the chosen folder.
3. The member prints the setup sheet (SCR-CAM-04) and takes both to the machine.
4. With another member present, the member runs the dry-run files and watches the motion above the blank.
5. Back in HackCAD the member ticks The dry run went well, then posts again with Dry run off.

**Alternatives and exceptions.**

- **1a** something blocks posting → no file is written; every reason is listed, and each opens the place to fix it.
- **1b** the member turns Dry run off on a first job → HackCAD asks for confirmation, with Keep dry run as the default button.
- **2a** a file cannot be written → none of the files are left in the folder, and the dialog names the folder and the cause.
- **4a** something moved the wrong way → the member does not tick the box; the machine profile is opened for a new air-cut test.

**Postconditions and record.** The project records which files were posted, for which machine, and whether they were dry-run files.

**Gate.** A person decides that the dry run went well; HackCAD never assumes it.

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-CAM-06 Machine a casting held in a vise { #uc-cam-06 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [DLG-CAM-01](#dlg-cam-01), [SCR-CAM-02](#scr-cam-02), [SCR-CAM-03](#scr-cam-03) | [FL-CAM-06](#fl-cam-06) |

**Serves.** [F-CAM-2](../definition/features/cam.md#f-cam-2-25d-operations), [F-CAM-4](../definition/features/cam.md#f-cam-4-toolpath-and-stock-simulation) · **Satisfies.** F-CAM-2.AC3, F-CAM-2.AC4, F-CAM-4.AC4

**Goal.** Finish a casting on its own shape, held in soft jaws.

**Preconditions.**

1. The part has an as-cast body, and a ready machine profile exists.

**Trigger.** The member clicks Job setup with the casting selected.

**Main success scenario.**

1. The member sets Stock to As-cast body and Workholding to Vise, soft jaws, and clicks the face that sits in the jaws (DLG-CAM-01).
2. The member clicks the inner face's centre as Zero and reads the grip check.
3. The member adds Face, then Drill on the tapped-hole group, then Bore on the bearing hole (SCR-CAM-02).
4. The member simulates and reads the final sizes (SCR-CAM-03).

**Alternatives and exceptions.**

- **2a** the gripped face is thin or rough, or the contact is small → an amber line says which and by how much; the member picks another face or clicks I have checked the grip.
- **3a** no tap of that size is in the space library → the tap operation offers Add bit and cannot be posted without one.

**Postconditions and record.** The job removes only the machining allowance and reaches the holes' thread and fit.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

## Flows

### FL-CAM-01 Can this job be posted? { #fl-cam-01 }

Use case [UC-CAM-05](#uc-cam-05) · screens [SCR-CAM-03](#scr-cam-03), [DLG-CAM-03](#dlg-cam-03), [SCR-CAM-04](#scr-cam-04)

**Flow chart.**

```mermaid
flowchart TD
  N1(["Post G-code clicked"])
  N2{"Simulated since the last change?"}
  N3{"Any finding left?"}
  N4{"Machine profile ready?"}
  N5{"Bits, feeds and speeds within limits?"}
  N6{"Member's dry run confirmed on this machine?"}
  N7["Dry run switched on; turning it off asks first"]
  N8[["Files written and read back without a difference"]]:::gate
  N9(["Files saved, setup sheet offered"]):::done
  N10(["No file written; every reason listed"]):::done
  N1 --> N2
  N2 -- "yes" --> N3
  N2 -- "no" --> N10
  N3 -- "yes" --> N10
  N3 -- "no" --> N4
  N4 -- "yes" --> N5
  N4 -- "no" --> N10
  N5 -- "yes" --> N6
  N5 -- "no" --> N10
  N6 -- "yes" --> N8
  N6 -- "no" --> N7
  N7 --> N8
  N8 -- "same" --> N9
  N8 -- "different" --> N10
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** The order of the questions does not matter to the member: the dialog lists all the reasons together, not just the first.

### FL-CAM-02 Machine setup and air cut { #fl-cam-02 }

Use case [UC-CAM-04](#uc-cam-04) · screens [DLG-CAM-04](#dlg-cam-04)

**Flow chart.**

```mermaid
flowchart TD
  N1(["New machine or Finish setup"])
  N2["Enter travel, feeds, spindle and units"]
  N3["Choose bit change, Z measurement and probe"]
  N4["Save and run the air-cut test"]
  N5{"What did the machine do?"}
  N6{"Bit-change commands known?"}
  N7["Flip that axis"]
  N8["Correct that axis's scale"]
  N9["Check the units"]
  N10(["Ready: can be used and shared"]):::done
  N11(["Saved as Not ready: cannot post"]):::done
  N1 --> N2
  N2 --> N3
  N3 --> N4
  N4 --> N5
  N5 -- "as drawn" --> N6
  N5 -- "an axis reversed" --> N7
  N5 -- "size off by 5% or less" --> N8
  N5 -- "size off by more than 5%" --> N9
  N6 -- "yes" --> N10
  N6 -- "no" --> N11
  N7 --> N4
  N8 --> N4
  N9 --> N2
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** The test file contains no bit change, so it can run before the bit-change commands are known.

### FL-CAM-03 Set up and simulate a two-sided job { #fl-cam-03 }

Use case [UC-CAM-01](#uc-cam-01) · screens [SCR-CAM-01](#scr-cam-01), [DLG-CAM-01](#dlg-cam-01), [SCR-CAM-02](#scr-cam-02), [SCR-CAM-06](#scr-cam-06), [DLG-CAM-02](#dlg-cam-02), [SCR-CAM-03](#scr-cam-03)

**Flow chart.**

```mermaid
flowchart TD
  N1(["The member clicks the CAM tab, or selects a face in Model and switches to CAM"])
  N2["The empty CAM workspace (SCR-CAM-01) offers Job setup; the member clicks it"]
  N3["In Job setup (DLG-CAM-01) the member picks the machine, the stock and the…"]
  N4{"the blank is larger than the machine's travel?"}
  N5["Setup A appears with one operation per machining feature; the member opens…"]
  N6{"the space has no suitable bit?"}
  N7["The member clicks Add setup and chooses On X axis (DLG-CAM-02), watches the…"]
  N8{"a pin hole does not return to its place?"}
  N9{"the member uses other CAM software?"}
  N10["The member clicks Simulate and watches the cut (SCR-CAM-03)"]
  N11{"the simulation has findings?"}
  N12["The panel reads 0 warnings for both setups, and Post G-code becomes available"]
  N13{"the model is edited afterwards?"}
  N14(["A job with two setups, a current clean simulation and a run time for each is…"]):::done
  N15(["the size line turns red with both sizes, and Create job is unavailable"]):::done
  N16(["an amber card offers the substitute with its consequence, or Add bit"]):::done
  N17(["the check names the pin and the distance, and offers Put pins on the axis"]):::done
  N18(["Export side saves DXF or SVG for the chosen setup"]):::done
  N19(["each is listed; clicking one jumps to the move and selects the operation"]):::done
  N20(["toolpaths refresh, the result is marked out of date, and Simulate is offered…"]):::done
  N1 --> N2
  N2 --> N3
  N3 --> N4
  N4 -- "yes" --> N15
  N4 -- "no" --> N5
  N5 --> N6
  N6 -- "yes" --> N16
  N6 -- "no" --> N7
  N7 --> N8
  N8 -- "yes" --> N17
  N8 -- "no" --> N9
  N9 -- "yes" --> N18
  N9 -- "no" --> N10
  N10 --> N11
  N11 -- "yes" --> N19
  N11 -- "no" --> N12
  N12 --> N13
  N13 -- "yes" --> N20
  N13 -- "no" --> N14
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** _Timing, concurrency, what happens when the app is closed mid-task._

### FL-CAM-04 Carve a relief { #fl-cam-04 }

Use case [UC-CAM-02](#uc-cam-02) · screens [SCR-CAM-01](#scr-cam-01), [DLG-CAM-05](#dlg-cam-05), [SCR-CAM-02](#scr-cam-02), [SCR-CAM-03](#scr-cam-03)

**Flow chart.**

```mermaid
flowchart TD
  N1(["The member clicks Relief in the CAM toolbar"])
  N2["In the Relief dialog (DLG-CAM-05) the member picks an image, or From a model"]
  N3{"the file is not an image that can be read?"}
  N4["The member sets width, maximum depth, base, which shade is high and smoothing…"]
  N5["The member clicks Create relief; a relief body appears, with a Relief rough…"]
  N6["The member reads the recommended finishing bit and the marked places that it…"]
  N7{"detail is finer than the bit?"}
  N8["The calculation runs in the background with its progress shown; the member…"]
  N9{"the member cancels?"}
  N10(["A relief body and two operations are stored; the carved result has been seen…"]):::done
  N11(["the dialog names the formats it accepts, and nothing is created"]):::done
  N12(["Use a smaller bit offers the next smaller tapered ball the space owns"]):::done
  N13(["the operations stay, marked as not calculated"]):::done
  N1 --> N2
  N2 --> N3
  N3 -- "yes" --> N11
  N3 -- "no" --> N4
  N4 --> N5
  N5 --> N6
  N6 --> N7
  N7 -- "yes" --> N12
  N7 -- "no" --> N8
  N8 --> N9
  N9 -- "yes" --> N13
  N9 -- "no" --> N10
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** _Timing, concurrency, what happens when the app is closed mid-task._

### FL-CAM-05 Mill a circuit board { #fl-cam-05 }

Use case [UC-CAM-03](#uc-cam-03) · screens [SCR-CAM-05](#scr-cam-05), [DLG-CAM-06](#dlg-cam-06), [SCR-CAM-03](#scr-cam-03), [DLG-CAM-03](#dlg-cam-03)

**Flow chart.**

```mermaid
flowchart TD
  N1(["The member clicks Mill this board on the board, or Import copper layers in…"])
  N2["CAM opens with the space's desktop CNC and copper-clad stock chosen…"]
  N3{"an imported layer has an open outline?"}
  N4["The member reviews the operations: isolation, one drill pass per hole size…"]
  N5{"a gap is narrower than the bit's cut?"}
  N6{"two nets touch?"}
  N7["The member turns on Height map and probes or touches off the grid points…"]
  N8{"the machine has no probe?"}
  N9["The member simulates each side (SCR-CAM-03) and posts (DLG-CAM-03)"]
  N10{"the machine profile is not complete?"}
  N11(["A job linked to the board is stored, with one file per side on a machine that…"]):::done
  N12(["the layer is named and the gap is marked"]):::done
  N13(["it is marked on the board, with Use a finer bit and Go to the board"]):::done
  N14(["the job says which, and it cannot be posted until the board is fixed"]):::done
  N15(["the manual Z-touch steps are shown instead"]):::done
  N16(["posting lists what is missing and opens the machine setup"]):::done
  N1 --> N2
  N2 --> N3
  N3 -- "yes" --> N12
  N3 -- "no" --> N4
  N4 --> N5
  N5 -- "yes" --> N13
  N5 -- "no" --> N6
  N6 -- "yes" --> N14
  N6 -- "no" --> N7
  N7 --> N8
  N8 -- "yes" --> N15
  N8 -- "no" --> N9
  N9 --> N10
  N10 -- "yes" --> N16
  N10 -- "no" --> N11
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** _Timing, concurrency, what happens when the app is closed mid-task._

### FL-CAM-06 Machine a casting held in a vise { #fl-cam-06 }

Use case [UC-CAM-06](#uc-cam-06) · screens [DLG-CAM-01](#dlg-cam-01), [SCR-CAM-02](#scr-cam-02), [SCR-CAM-03](#scr-cam-03)

**Flow chart.**

```mermaid
flowchart TD
  N1(["The member clicks Job setup with the casting selected"])
  N2["The member sets Stock to As-cast body and Workholding to Vise, soft jaws, and…"]
  N3["The member clicks the inner face's centre as Zero and reads the grip check"]
  N4{"the gripped face is thin or rough, or the contact is small?"}
  N5["The member adds Face, then Drill on the tapped-hole group, then Bore on the…"]
  N6{"no tap of that size is in the space library?"}
  N7["The member simulates and reads the final sizes (SCR-CAM-03)"]
  N8(["The job removes only the machining allowance and reaches the holes' thread…"]):::done
  N9(["an amber line says which and by how much; the member picks another face or…"]):::done
  N10(["the tap operation offers Add bit and cannot be posted without one"]):::done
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

## Screens

### DLG-CAM-01 Job setup { #dlg-cam-01 }

**Kind:** Panel · **Use cases:** [UC-CAM-01](#uc-cam-01), [UC-CAM-06](#uc-cam-06) · **Status:** draft

**Purpose.** Four choices describe the job: the machine, the blank, how it is held and the zero. A machine that is not ready can still be used for planning, so a member can learn before the machine is measured.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/cam"
@Screen(title: "castframe — HackCAD", id: "DLG-CAM-01", device: .wide)

AppWindow(tab: "CAM", type: "Machining", units: "mm · 0.01", selected: "1 face selected", hint: "Click a corner of the blank to put the zero there, or drag the zero") tools: {
  CamTools(on: "Job setup")
} left: {
  Label("Model tree")
  TreeWidget {
    TreeWidgetItem("Finished frame").selected()
    TreeWidgetItem("As-cast body")
  }
  .frame(maxHeight: .infinity)
} viewport: {
  ZStack(alignment: .bottomTrailing) {
    Viewport(picture: "DLG-CAM-01/vise.svg", cube: "shared/cube-iso.svg")
    HStack(spacing: 8) {
      Callout(5)
      Text("The point on your blank where you touch off the bit. The machine measures everything from here.")
        .padding(8).frame(width: 290).background(.surface).border(.separator).id("E5").ref("F-CAM-1.AC2")
    }
    .padding(.trailing, 8).padding(.bottom, 96)
  }
} right: {
  Label("Job setup")
  VBoxLayout(alignment: .leading, spacing: 9) {
    HStack(spacing: 6) {
      FormLayout {
        FormRow("Name:") { LineEdit("castframe") }
        FormRow("Part to cut:") { ComboBox(items: ["Finished frame", "As-cast body"], currentText: "Finished frame") }
      }
      .id("E9")
      Callout(9)
    }
    HStack(spacing: 6) { Text("Machine").bold(); Callout(1) }
    ComboBox(items: ["Shapeoko 3 XL · Ready", "New machine"], currentText: "Shapeoko 3 XL · Ready").id("E1")
    HStack { PushButton("Change setup"); Spacer() }
    HStack(spacing: 6) { Text("Stock").bold(); Callout(2) }
    VStack(alignment: .leading, spacing: 6) {
      HStack(spacing: 6) { RadioButton("Part + margin"); LineEdit("5 mm").disabled().frame(width: 70) }
      RadioButton("From the stock library")
      RadioButton("As-cast body", checked: true)
    }
    .id("E2")
    HStack(spacing: 6) {
      VStack { GreenLine(text: "Blank 200 × 140 mm, 25 mm thick"); Text("Travel 812 × 406 mm") }.frame(maxWidth: .infinity).id("E3").ref("F-CAM-1.AC3")
      Callout(3)
    }
    HStack(spacing: 6) { Text("Workholding").bold(); Callout(6) }
    VStack(alignment: .leading, spacing: 6) {
      RadioButton("Spoilboard and clamps")
      RadioButton("Vise with soft jaws", checked: true)
      RadioButton("Tape")
      HStack(spacing: 6) { Text("✓ 1 face").bold(); PushButton("Pick another face") }
      HStack(spacing: 6) { Text("Jaw width:"); LineEdit("100 mm").frame(width: 70); Text("Jaw height:"); LineEdit("25 mm").frame(width: 64) }
    }
    .id("E6")
    HStack(spacing: 6) {
      VStack { GreenLine(text: "The jaws have enough contact: 82 % of their area.") }.frame(maxWidth: .infinity).id("E7").ref("F-CAM-4.AC4")
      Callout(7)
    }
    HStack(spacing: 6) { Text("Zero").bold(); Callout(4) }
    HStack(alignment: .center, spacing: 16) {
      VStack(alignment: .leading, spacing: 8) { RadioButton("Top", checked: true); RadioButton("Bottom"); PushButton("Pick a point") }
      VStack(spacing: 3) {
        Text("back").font(.caption).foregroundStyle(.secondary)
        VStack(spacing: 5) {
          HStack(spacing: 12) { RadioButton(""); RadioButton(""); RadioButton("") }
          HStack(spacing: 12) { RadioButton(""); RadioButton("", checked: true); RadioButton("") }
          HStack(spacing: 12) { RadioButton(""); RadioButton(""); RadioButton("") }
        }
        .padding(8).background(.surface).border(.blue)
        Text("front").font(.caption).foregroundStyle(.secondary)
      }
    }
    .id("E4")
    Spacer()
    HStack(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("Create job", default: true).id("E8"); Callout(8) }
  }
  .padding(6).frame(maxHeight: .infinity)
} history: {
  Step(label: "Outline"); Step(label: "Rim and rib"); Step(label: "Wheel holes"); Step(label: "Bearing bore"); Step(label: "Pattern"); Step(label: "As-cast body")
  RollbackBar()
}
```

**States.**

- state no machine: cannot come up, because the Shapeoko 3 XL ships with HackCAD and is always in the list
- state does not fit: the blank is larger than the travel → "The blank is 40 × 15 in. The Shapeoko 3 XL can move 32 × 16 in."
- state machine not ready: an incomplete profile is chosen → "You can plan and simulate on this machine, but not post: travel Z is missing." with Finish setup
- state nothing to machine: the model has no machining feature → the job is made with an empty setup; the CAM tab then says how operations are added (SCR-CAM-01.S7)
- state nothing to cut: the model has no body → Create job is unavailable, with the reason above it

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Machine | profiles, space library first | Drop-down with "Ready" or "Not ready: travel missing" beside each name, and "Missing" beside a machine that a job names and no library holds; New machine at the end opens the machine setup (DLG-CAM-04); below it Finish setup for a machine that is not ready, or Change setup |
| Stock | model, stock library | Part + margin (with the margin field, 1/2 in for wood projects), From the stock library, or Body (such as As-cast body) |
| Size line | stock and machine travel | Size and thickness of the blank with a check mark if it fits, and the travel below it, such as "Blank 21 × 15 in, 3/4 in thick ✓" and "Travel 32 × 16 in"; both in red if it does not fit; "Travel not known" and no check mark for a machine without travel |
| Zero | stock | Top or bottom, nine positions, and Pick a point for any other place on the blank; the default is the top, front-left corner |
| Explanations | help text | On hover or focus. Zero: "The point on your blank where you touch off the bit. The machine measures everything from here." Stock margin: "Extra material around the part. It holds the tabs and the pins." |
| Workholding | model | Spoilboard and clamps, Vise with soft jaws, or Tape, for the setup that is chosen in the job; none is chosen at the start. With clamps "Add a clamp", a list of them and for the chosen one "From the left", "From the front", "Along X", "Along Y" and "Height"; with a vise "Click the face that sits in the jaws", then "✓ 1 face" and "Pick another face", with "Jaw width" and "Jaw height" |
| Grip check | contact result | A green check with "The jaws have enough contact" and the share of their area, or an amber reason with "I have checked the grip". Tape, no clamp and no choice are never green, because HackCAD cannot check them |
| Create job | - | Creates the job and setup A, or saves the change of one that exists (the button then reads Save); unavailable while the blank does not hold the part or does not fit, with the reason above it |
| Name and part | model | The name of the job, which starts as that of the project, and Part to cut when the model has more than one body |

</div>

**Entry and exit.**

- entry: Job setup in the toolbar; Escape cancels without creating a job
- Clicking a corner, an edge middle or the centre of the stock in the viewport, or dragging the zero marker there, sets the same value as the Zero field; with Pick a point any place on the blank can be clicked
- A clamp or a jaw is drawn in the view where its numbers put it, and follows them

### DLG-CAM-02 Add setup { #dlg-cam-02 }

**Kind:** Panel · **Use cases:** [UC-CAM-01](#uc-cam-01) · **Status:** draft

**Purpose.**

The flip is the step most often done wrong at the machine, so it is shown, checked and later printed.

**As built (#94).** The pins are typed as a distance from the edge of the blank and are not dragged in the view: the axis is fixed, so one number says it all. The panel also tells how long the pins may be, because a longer one stands in the way of the bit. The outline is cut around the part, so its bit needs room between the part and the pins; when it does not have it, the panel says which margin is enough. The first setup can be turned as well; then nothing was cut before it and no pins are needed.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/cam"
@Screen(title: "router-table-top — HackCAD", id: "DLG-CAM-02", device: .wide)

AppWindow(tab: "CAM", type: "Woodworking", selected: "Setup A", hint: "The pins stand beside the part, on the line around which the blank is turned") tools: {
  CamTools(on: "Add setup")
} left: {
  Label("Job").bold()
  HBoxLayout(spacing: 4) { Text("Shapeoko 3 XL · 21 × 15 in ·"); Text("✓ fits").foregroundStyle(.green).bold() }.padding(.horizontal, 6).padding(.bottom, 4)
  VStack(alignment: .leading, spacing: 0) {
    SetupRow(name: "Setup A · top")
    OpRow(name: "1 Pocket · T-track slots", bit: "T1 · 1/4 in flat upcut")
    OpRow(name: "2 Contour · bit opening", bit: "T1 · 1/4 in flat upcut")
    OpRow(name: "3 Drill · screw holes", bit: "T3 · 1/8 in flat")
    OpRow(name: "4 Countersink · screws", bit: "T5 · 90° V-bit")
    OpRow(name: "5 Engrave · fence scale", bit: "T2 · 60° V-bit")
    Spacer()
  }
  .frame(maxWidth: .infinity, maxHeight: .infinity).background(.surface).border(.separator)
} viewport: {
  Viewport(picture: "DLG-CAM-02/flip.svg", cube: "shared/cube-iso.svg").id("E2").ref("F-CAM-1.AC4")
} right: {
  Label("Add setup")
  VBoxLayout(alignment: .leading, spacing: 12) {
    HStack(spacing: 6) { Text("Flip").bold(); Callout(1) }
    VStack(alignment: .leading, spacing: 6) {
      RadioButton("On X axis", checked: true); RadioButton("On Y axis"); RadioButton("Same side up")
    }
    .id("E1")
    HStack(alignment: .top, spacing: 6) {
      Text("Turn the blank over so that the front edge goes to the back.").frame(maxWidth: .infinity, alignment: .leading).id("E5").ref("F-CAM-1.AC5")
      Callout(5)
    }
    PushButton("Replay")
    HStack(spacing: 6) { Text("Registration pins").bold(); Callout(3) }
    FormLayout {
      FormRow("Pin diameter:") { LineEdit("1/4") }
      FormRow("Pin 1:") { HStack(spacing: 6) { LineEdit("1/4"); Text("from the left edge") } }
      FormRow("Pin 2:") { HStack(spacing: 6) { LineEdit("1/4"); Text("from the right edge") } }
    }
    .id("E3")
    HStack(spacing: 6) {
      VStack { GreenLine(text: "Pin holes line up") }.frame(maxWidth: .infinity).id("E4")
      Callout(4)
    }
    Text("Cut the pins to 0.61 in or shorter. A longer one stands in the way of the bit.").frame(maxWidth: .infinity, alignment: .leading)
    Spacer()
    HStack(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("Add setup", default: true).id("E6"); Callout(6) }
  }
  .padding(6).frame(maxHeight: .infinity)
} history: {
  Step(label: "Stock: 3/4 in MDF"); Step(label: "Table top"); Step(label: "Pocket: slots"); Step(label: "Bit opening"); Step(label: "Screw holes"); Step(label: "Fence scale"); Step(label: "Pocket: recess")
  RollbackBar()
}
```

**States.**

- state no room: the margin is too small for the pins → "The margin must be at least 0.487 in for these pins." with Use this margin, which a blank with a margin has; for any other blank the line asks for a larger one
- state pins wrong: E4 reports an error → the setup can be added, but posting stays blocked

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Flip | - | On X axis, On Y axis, or Same side up, each with the edge that goes over on hover |
| Flip animation | stock and axis | The blank turns over in the viewport in 1.5 s, with its front edge marked and named and for a turn on the Y axis its left edge as well; the two pins stand still, and the part is drawn faintly as the model has it and does not turn; Replay in the panel repeats it |
| Registration pins | job | Pin diameter (1/4 in), and two pins placed in the margin on the flip axis; for each its distance from the edge of the blank along the axis, which is typed |
| Pin check | both setups | "Pin holes line up ✓", or "Pin 1 lands 1.0 in from its hole" with Put pins on the axis; below it a pin that stands in the part and how long the pins may be, so that the bit passes over them |
| Flip wording | axis | "Turn the blank over so that the front edge goes to the back." or "Turn the blank over so that the left edge goes to the right.", also on the setup sheet |
| Add setup button | - | Add setup, or Save when an existing setup is changed; creates the setup, adds the pin holes first in the first setup and the outline last in the last |

</div>

**Entry and exit.**

- entry: Add setup in the toolbar, or Change setup… in the right-click menu of a setup; Escape cancels

### DLG-CAM-03 Post G-code { #dlg-cam-03 }

**Kind:** Dialog · **Use cases:** [UC-CAM-03](#uc-cam-03), [UC-CAM-05](#uc-cam-05) · **Status:** draft

**Purpose.**

The last step before a machine. The dialog shows either what will be written or every reason why nothing can be. It never calls a file safe: it says what was not checked.

**As built (#96).** The dialog grows with its content and does not block the window behind it. A machine with missing values is completed or changed for another one in Job setup.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/cam"
@Screen(title: "Post G-code", id: "DLG-CAM-03", device: .fit, chrome: "windows", window: "dialog")

struct FileRow: View {
  var name: String
  var what: String
  var selected: Bool = false
  var body: some View {
    VStack(alignment: .leading, spacing: 2) { Text(name); Text(what) }
      .foregroundStyle(selected ? .white : .primary).padding(6).frame(maxWidth: .infinity, alignment: .leading).background(selected ? .blue : .surface)
  }
}
struct Line: View {
  var text: String
  var body: some View { Text(text).font(.system(size: 12, design: .monospaced)) }
}
struct ReasonRow: View {
  var text: String
  var button: String
  var body: some View {
    HStack(spacing: 8) { Text(text).frame(maxWidth: .infinity, alignment: .leading); PushButton(button) }
  }
}

HStack(alignment: .top, spacing: 20) {
  VStack(alignment: .leading, spacing: 10) {
    Text("Nobody has checked the directions, units and lengths of this machine on the machine itself: no air-cut test confirms them. Run that test before you cut (Set up machine).").foregroundStyle(.red)
    HStack(spacing: 8) { Text("Shapeoko 3 XL · one file for each setup, with a pause for each bit").id("E1"); Callout(1) }
    HStack(alignment: .top, spacing: 8) {
      VStack(spacing: 0) {
        FileRow(name: "1. router-table-top_A-DRYRUN.nc", what: "Setup A · T3 1/8 in flat, T1 1/4 in flat upcut · 31 min", selected: true)
        FileRow(name: "2. router-table-top_B-DRYRUN.nc", what: "Setup B · T1 1/4 in flat upcut · 18 min")
      }
      .frame(maxWidth: .infinity).border(.separator).id("E2").ref("F-CAM-5.AC1")
      Callout(2)
    }
    HStack(spacing: 6) { Text("router-table-top_A-DRYRUN.nc starts with"); Callout(3) }
    VStack(alignment: .leading, spacing: 3) {
      Line(text: "( DRY RUN: nothing is cut. Every move is 35.05 mm higher than in the )")
      Line(text: "( job, and the spindle stays off. Do not switch it on by hand. )")
      Line(text: "( Project router-table-top, job Job 1 )")
      Line(text: "( Setup A, file 1 of 2 )")
      Line(text: "( Machine Shapeoko 3 XL )")
      Line(text: "( Nobody has checked the directions, units and lengths of this )")
      Line(text: "( machine on the machine itself: no air-cut test confirms them. )")
      Line(text: "( Units millimeters )")
      Line(text: "( Blank 21 x 15 x 0.75 in )")
      Line(text: "( Zero top, front-left corner )")
      Line(text: "( T3 1/8 in flat, drawer B1, 18000 rpm )")
    }
    .padding(8).frame(maxWidth: .infinity, alignment: .leading).background(.surface).border(.separator).id("E3")
    HStack(alignment: .top, spacing: 8) {
      VStack(alignment: .leading, spacing: 4) {
        CheckBox("Dry run", checked: true)
        Text("Runs the whole job in air, spindle off, 10 mm or more above the blank.")
        Text("On because nobody has confirmed a dry run of yours on this machine yet.")
      }
      .frame(maxWidth: .infinity, alignment: .leading).id("E4").ref("F-CAM-5.AC3")
      Callout(4)
    }
    HStack(alignment: .top, spacing: 8) {
      VStack(alignment: .leading, spacing: 6) {
        Text("HackCAD cannot see the machine: check where the blank lies, that it is held, and that clamps and screws are clear of the path.")
        Text("Stay at the machine for the whole run, with the stop within reach.")
        Text("The file stops for every bit, and Z has to be set again at that stop. Not every program that sends files lets you do that. Try it in the dry run. If it does not work, do not cut with this file: the profile of the machine then has to say one file for each bit.")
        Text("Not checked: a bit that bends, wobbles or is worn, a part or an offcut that comes loose, a blank of another size than entered, and a zero that is set wrong.")
        HStack(spacing: 8) { Text("Folder"); Text("Space/cnc").frame(maxWidth: .infinity, alignment: .leading); PushButton("Change folder") }
      }
      .frame(maxWidth: .infinity, alignment: .leading).id("E6")
      Callout(6)
    }
    HStack(spacing: 8) { Spacer(); PushButton("Close"); PushButton("Save files", default: true).id("E7"); Callout(7) }
  }
  .frame(width: 560)
  Divider()
  VStack(alignment: .leading, spacing: 14) {
    StateCaption(text: "When posting is blocked, this takes the place of the files:")
    HStack(spacing: 8) { Text("This job cannot be posted yet").bold(); Callout(5) }
    VStack(alignment: .leading, spacing: 8) {
      ReasonRow(text: "Pocket (Extrude 2) needs a bit.", button: "Open the cut")
      ReasonRow(text: "This job has not been simulated to its end. Simulate it first.", button: "Simulate")
      ReasonRow(text: "Unmeasured is not set up: travel Z: must be over 0.", button: "Choose the machine")
    }
    .frame(maxWidth: .infinity).id("E5").ref("F-CAM-5.AC2")
    HStack(spacing: 8) { Spacer(); PushButton("Close", default: true) }
    Divider()
    StateCaption(text: "After dry-run files were saved:")
    Text("2 files saved").bold()
    Text("From an earlier post, and no longer matching this job: router-table-top_C.nc. Do not run them. HackCAD does not delete them.").foregroundStyle(.red)
    Text("Also there from an earlier post of the same job: router-table-top_A.nc, router-table-top_B.nc. Look at the name before you start a file.")
    HStack(spacing: 8) { CheckBox("The dry run went well").id("E8"); Callout(8) }
    HStack(spacing: 8) { Spacer(); PushButton("Open folder"); PushButton("Print setup sheet"); PushButton("Close", default: true) }
  }
  .frame(width: 430)
}
.padding(16)
```

**States.**

- state blocked: at least one reason → "This job cannot be posted yet" with E5; Save files is absent, not just greyed
- state machine not ready: values are missing → every missing value by name, with Choose the machine, which opens Job setup, where Finish setup opens the machine setup (DLG-CAM-04)
- state ready: no reasons → files listed and Save files available
- state saved: files written → names and folder, with Open folder and Print setup sheet
- state write error: the folder cannot be written → "Nothing was saved" with the cause and Change folder
- state older files: the job changed after posting → the date of the files, and "no longer match this job. Do not run them."
- state files left: files of an earlier post are still there and this post does not replace them → their names: in the warning colour "no longer matching this job" with "Do not run them." for old ones, and "Also there from an earlier post of the same job" with "Look at the name before you start a file." for the others
- state machine untested: no air-cut test confirms the machine → in the warning colour above the files, that nobody has checked its directions, units and lengths on the machine itself, and to run that test before cutting; Save files stays available

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Machine and method | profile | "Shapeoko 3 XL · one file for each setup, with a pause for each bit", or "one file for each bit" |
| File list | job and profile | Names in the order they run, with the setup, bits and run time; it always holds the whole job, and a cut that is switched off is named in the notes above the folder |
| Summary preview | each file's header | How the selected file starts, under "starts with" and its name: dry run, project, setup, machine, units, blank, zero, bits and turn |
| Dry run | member and machine | Check box with "Runs the whole job in air, spindle off, 10 mm or more above the blank." On until the member has confirmed a dry run on this machine, with "On because nobody has confirmed a dry run of yours on this machine yet."; when off it says "The files cut for real: the spindle turns and the bit goes into the blank." |
| Reasons list | posting checks | Replaces E2, E3 and E6 when posting is blocked; each line says what is wrong and has a button that opens the place to fix it: Simulate, Go to the move, Open the cut, Open the setup, Open Job setup or Choose the machine |
| Folder | space setting | The folder cnc in the space's folder when there is one, otherwise the space's or the project's folder, with Change folder; above it what HackCAD cannot see or did not check, and that the member stays at the machine with the stop within reach |
| Save files | - | Writes all the files, or none |
| The dry run went well | member | Check box shown after dry-run files were saved for this machine; a change of the machine's profile that changes what a file does takes the confirmation back |

</div>

**Entry and exit.**

- entry: Post G-code in the toolbar or in SCR-CAM-03; it can always be opened, so that the reasons can be read; the job is checked again each time and whenever a choice changes
- Turning Dry run off before E8 is ticked asks "Cut for real on your first run?" with Keep dry run as the default and Cut for real as the other button; the question repeats S8 where it applies; the answer counts for this dialog only
- If a file of the same name exists, Replace, Save with a new name and Cancel are offered

### DLG-CAM-04 Machine setup { #dlg-cam-04 }

**Kind:** Wizard · **Use cases:** [UC-CAM-04](#uc-cam-04) · **Status:** draft

**Purpose.**

Asks for measured values instead of guesses, and proves them with a test that cannot cut.

The spindle never starts and nothing is cut in the test. The file is written by the same writer and read back by the
same checks as a job's G-code. Published values are helpful to start from, but only a measurement on the machine itself
proves them, so they keep their note.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/cam"
@Screen(title: "Machine setup", id: "DLG-CAM-04", device: .fit)

let published = "Published value, not measured on this machine: Carbide 3D, Carbide Compact Router: 12,000 to 30,000 rpm, set with a dial."

struct Page: View {
  var step: String
  var heading: String
  var back: Bool = true
  var next: String = "Next"
  var isStopped: Bool = false
  var height: Double = 590
  @ViewBuilder var content: some View
  var body: some View {
    VStack(alignment: .leading, spacing: 10) {
      HStack { Text(heading).font(.headline); Spacer(); Text(step).foregroundStyle(.secondary) }
      content
      Spacer()
      HStack(spacing: 8) { PushButton("Close"); Spacer(); PushButton("Back").disabled(!back); PushButton(next, default: true).disabled(isStopped) }
    }
    .padding(14).frame(width: 420, height: height).border(.separator)
  }
}

struct Typed: View {
  var name: String
  var value: String
  var other: String = ""
  var body: some View {
    HStack(spacing: 8) { Text(name).frame(width: 118, alignment: .leading); LineEdit(value).frame(width: 130); if other != "" { Text(other).foregroundStyle(.secondary) } }
  }
}

VStack(alignment: .leading, spacing: 16) {
  HStack(alignment: .top, spacing: 16) {
    Page(step: "step 1 of 6", heading: "Name and start", back: false) {
      HStack(alignment: .top, spacing: 8) {
        VStack(alignment: .leading, spacing: 8) {
          Text("Start from")
          ComboBox(items: ["Generic G-code machine", "Copy of Shapeoko 3 XL"], currentText: "Copy of Shapeoko 3 XL")
          Text("The travel and the air-cut test are not copied: they are true only of the machine itself.").foregroundStyle(.secondary)
        }
        .frame(maxWidth: .infinity, alignment: .leading).id("E1")
        Callout(1)
      }
      HStack(spacing: 8) {
        Typed(name: "Name", value: "Shapeoko, back bench").frame(maxWidth: .infinity).id("E12")
        Callout(12)
      }
    }
    Page(step: "step 2 of 6", heading: "Travel, units and feeds", isStopped: true) {
      HStack(alignment: .top, spacing: 8) {
        VStack(alignment: .leading, spacing: 8) {
          Typed(name: "Travel X", value: "812 mm", other: "31.969 in")
          Typed(name: "Travel Y", value: "406 mm", other: "15.984 in")
          Typed(name: "Travel Z", value: "")
          Text("Move to one end, set the position to zero, move to the other end and type what you read.").foregroundStyle(.red)
        }
        .frame(maxWidth: .infinity, alignment: .leading).id("E2").ref("F-CAM-6.AC1")
        Callout(2)
      }
      HStack(alignment: .top, spacing: 8) {
        VStack(alignment: .leading, spacing: 8) {
          Text("Units of its G-code")
          HStack(spacing: 14) { RadioButton("Millimetres", checked: true); RadioButton("Inches") }
          Typed(name: "Highest feed X, Y", value: "5000 mm/min", other: "196.850 in/min")
          Typed(name: "Highest feed Z", value: "2000 mm/min", other: "78.740 in/min")
        }
        .frame(maxWidth: .infinity, alignment: .leading).id("E3")
        Callout(3)
      }
    }
    Page(step: "step 3 of 6", heading: "Spindle") {
      HStack(alignment: .top, spacing: 8) {
        VStack(alignment: .leading, spacing: 8) {
          Typed(name: "Lowest speed", value: "12000 rpm")
          Text(published).foregroundStyle(.secondary)
          Typed(name: "Highest speed", value: "30000 rpm")
          Text(published).foregroundStyle(.secondary)
          Text("Who starts the spindle?").padding(.top, 6)
          RadioButton("The G-code")
          RadioButton("I switch it by hand", checked: true)
        }
        .frame(maxWidth: .infinity, alignment: .leading).id("E4")
        Callout(4)
      }
    }
  }
  HStack(alignment: .top, spacing: 16) {
    Page(step: "step 4 of 6", heading: "Bit changes and probe", height: 660) {
      HStack(alignment: .top, spacing: 8) {
        VStack(alignment: .leading, spacing: 8) {
          Text("Bits are changed")
          RadioButton("During the job", checked: true)
          RadioButton("One file per bit")
          Text("Then Z is measured again with").padding(.top, 4)
          RadioButton("Bitsetter")
          RadioButton("Probe")
          RadioButton("I touch off by hand", checked: true)
        }
        .frame(maxWidth: .infinity, alignment: .leading).id("E5")
        Callout(5)
      }
      HStack(alignment: .top, spacing: 8) {
        VStack(alignment: .leading, spacing: 6) {
          Text("Bit-change commands")
          Text("Not set up").foregroundStyle(.secondary)
          PushButton("How staff set them up")
        }
        .frame(maxWidth: .infinity, alignment: .leading).id("E6")
        Callout(6)
      }
      HStack(alignment: .top, spacing: 8) {
        VStack(alignment: .leading, spacing: 6) {
          Text("Is there a probe? It measures how flat a blank is.")
          HStack(spacing: 14) { RadioButton("Yes"); RadioButton("No", checked: true) }
        }
        .frame(maxWidth: .infinity, alignment: .leading).id("E7")
        Callout(7)
      }
      HStack(alignment: .top, spacing: 8) {
        VStack(alignment: .leading, spacing: 6) {
          Text("Does it mill the circuit boards here? Mill this board then takes it without asking.")
          HStack(spacing: 14) { RadioButton("Yes"); RadioButton("No", checked: true) }
          HStack(spacing: 8) { Text("Hole for a jumper wire"); LineEdit("0.9 mm").frame(width: 120) }
          HStack(spacing: 8) { Text("Ring around it"); LineEdit("2 mm").frame(width: 120) }
        }
        .frame(maxWidth: .infinity, alignment: .leading).id("E13")
        Callout(13)
      }
    }
    Page(step: "step 5 of 6", heading: "Air-cut test", height: 1290) {
      HStack(alignment: .top, spacing: 8) {
        VStack(alignment: .leading, spacing: 8) {
          Text("A 50 mm square, a 50 mm circle and a 20 mm Z move. The spindle stays off, and the shapes are drawn 10 mm above zero.")
          Text("Take the bit out. A pen in its place draws the square. Jog X, Y and Z to about the middle of the machine and set the zero of all three there. Then measure the free room with a ruler from its tip, whatever is typed in as the travel: 60 mm each way along X and Y, 45 mm up and 30 mm down. With less than 30 mm in any direction, do not run it.")
          Text("Keep a hand on the emergency stop. The machine does this:")
          Text("1. Z goes up 1 mm, slowly, X goes right 1 mm and Y goes back 1 mm. After each it stands still for 5 seconds. Then it holds at stop 1.")
          Text("Stop at once if one goes the wrong way, goes much farther than 1 mm, or does not stand still after the first millimeter.")
          Text("2. Z goes up 4 mm, X goes right 4 mm and Y goes back 4 mm. It holds at stop 2. Each is now 5 mm from the zero. End the test if one is more than 6 mm. Read the height of Z.")
          Text("3. Z goes up 20 mm. It holds at stop 3. Read the height of Z again. If it is 20 mm higher, lay a board with paper under the pen, 15 mm below its tip.")
          Text("4. It goes to the front-left corner. Z goes down 15 mm. It draws the square and the circle. Z goes up 15 mm. Nothing stops in between: measure the square only after the end of the file.")
          Text("At a stop it stands still until you press resume on the controller. Take your hands away first; the line at the stop says where it goes next. If it moves on by itself at a stop, stop it, and do not cut with files from HackCAD on this machine: it would not hold for a bit change either.")
          HStack(spacing: 8) { PushButton("Save test file"); PushButton("Open folder") }
          Text("Saved as shapeoko-back-bench-AIRCUT-8729.nc in G-code")
          Text("Older test files in this folder: shapeoko-back-bench-AIRCUT-8032.nc. Do not run them. HackCAD does not delete them.")
        }
        .frame(maxWidth: .infinity, alignment: .leading).id("E8")
        Callout(8)
      }
      HStack(alignment: .top, spacing: 8) {
        VStack(alignment: .leading, spacing: 8) {
          Text("What happened?").bold()
          HStack(spacing: 6) { Text("Number of the test that you ran"); LineEdit("8729").frame(width: 56) }
          Text("It is in the first line of the file on the controller.")
          CheckBox("It went much too far, so I stopped it")
          Text("Answer by where the bit goes over the work: first up, then to the right, then to the back, away from you. When the table moves instead, the table goes the other way: for the bit to go to the back, the table comes toward you.")
          ForEach(["X, to the right", "Y, to the back", "Z, up first"]) { a in
            HStack(spacing: 8) { Text(a).frame(width: 90, alignment: .leading); RadioButton("Moved the right way", checked: true); RadioButton("Moved the wrong way") }
          }
          Text("Measure the square that the pen drew, after the end of the file. The numbers on the screen of the controller prove nothing.")
          Text("For Z, read the height at stop 2 and at stop 3, while it stands still. The second is 20 mm higher. A ruler reads to about half a millimeter, so HackCAD takes 0.5 mm as right and corrects nothing smaller.")
          HStack(spacing: 6) { Text("Measured width"); LineEdit("50").frame(width: 56); Text("mm"); Text("depth"); LineEdit("50").frame(width: 56); Text("mm") }
          HStack(spacing: 6) { Text("Z between stop 2 and stop 3"); LineEdit("20").frame(width: 56); Text("mm") }
          HStack(spacing: 8) { Text("The circle was round"); RadioButton("Yes", checked: true); RadioButton("No") }
          PushButton("Check the result")
        }
        .frame(maxWidth: .infinity, alignment: .leading).id("E9").ref("F-CAM-6.AC2")
        Callout(9)
      }
    }
    Page(step: "step 6 of 6", heading: "Result", next: "Done") {
      HStack(alignment: .top, spacing: 8) {
        VStack(alignment: .leading, spacing: 10) {
          Text("Ready ✓").font(.title3).bold()
        }
        .frame(maxWidth: .infinity, alignment: .leading).id("E10")
        Callout(10)
      }
      HStack(spacing: 8) { PushButton("Save to space library").id("E11").ref("F-CAM-6.AC4"); Callout(11); Spacer() }
      Divider()
      StateCaption(text: "When something is missing:")
      Text("Not ready").font(.title3).bold()
      Text("Step 4: bit-change block missing")
      Text("Step 5: air cut not confirmed yet")
      Text("You can plan and simulate with this machine, but not post")
      PushButton("Save to space library").disabled(true)
    }
  }
}
.padding(20)
```

**States.**

- state incomplete: a required value is empty → Next unavailable; the first empty field is marked with what to measure
- state correction: an axis or scale was corrected → "X has been flipped. Run the test again before using this machine."
- state units: the measured size is off by more than 5% → "The square is 1.97 mm instead of 50 mm. The units are probably wrong.", with the steps per millimeter in the controller as the usual cause; also when the test was stopped because the machine went much too far
- state not ready: saved without bit-change commands → "You can plan and simulate with this machine, but not post"
- state published value: a value comes from the maker's data → "Published value, not measured on this machine" with its source under the field, until the member types one

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Start from | profiles | For a new machine only, until it is kept: Generic G-code machine, or Copy of one of the machines in the list, with a line that says what is not copied |
| Travel X, Y, Z | member | Three lengths, empty until typed, with the jog guide: "Move to one end, set the position to zero, move to the other end and type what you read." |
| Units and feeds | member | Millimetres or Inches, then the highest feed for X and Y and for Z, with the other unit beside each value |
| Spindle | member | Lowest and highest speed, and "Who starts the spindle?": The G-code, or I switch it by hand |
| Bit changes | member | During the job, or One file per bit; during the job, how Z is measured again: Bitsetter, Probe, or I touch off by hand; with a Bitsetter, who starts it |
| Bit-change commands | profile's template | Read-only summary; "Not set up" has the button "How staff set them up", which says where the machine's file is and what to write |
| Probe | member | Yes or No, with what it is used for |
| Air-cut test | generated file | "A 50 mm square, a 50 mm circle and a 20 mm Z move. The spindle stays off, and the shapes are drawn 10 mm above zero.", where to set zero and which free room to measure there with a ruler from the tip of the pen that draws the square, when the paper comes under it, all moves and stops of the file in their order and when to stop it, taking the hands away before resuming, Save test file, then the name, with the number of the test, and the folder of the file with Open folder; "Older test files in this folder: ‹names›. Do not run them. HackCAD does not delete them." when there are some; above it, when the test of another member failed, what was wrong, who reported it and when, and that the own version is not ready until a new test confirms it |
| What happened? | member | Once a test file is saved, also on a ready machine: Number of the test that you ran, with "It is in the first line of the file on the controller."; "It went much too far, so I stopped it"; for each axis Moved the right way, or Moved the wrong way, by where the bit goes over the work, with a sentence for a machine whose table moves; the measured width and depth, and Z between stop 2 and stop 3, all unnecessary when the test was stopped; that the square is measured after the end of the file; The circle was round, Yes or No; Check the result; then what follows from it, for a shared machine that failed for whom it is stopped and who still has to be told, or why nobody is warned, and, when a bad result could not be saved, that the machine counts as not ready only until HackCAD is closed |
| Result | checks | "Ready" with a check mark, or Not ready with the list of what is missing and its step; below it who changed what and when |
| Save to space library | - | Shares a ready profile with every member; Replace version N when the space has another version than the one that this machine is made from, after showing who and what |
| Name | member | What members see in the machine list, such as "Shapeoko, back bench"; on the first step, filled with the name of the machine copied |
| Circuit boards | member | "Does it mill the circuit boards here? Mill this board then takes it without asking." Yes or No, on the step with the bit changes; no machine has Yes before a member says so, and a copy of a machine starts without it. It is shared with the machine, and it does not undo the air-cut test. Below it "Hole for a jumper wire" and "Ring around it", the drill and the pad of new jumpers; empty they are 0.9 mm and 2 mm |

</div>

**Entry and exit.**

- entry from Job setup: New machine in the machine list, Finish setup on an incomplete profile, which opens at the first missing value, or Change setup on a ready one
- Closing the wizard keeps what was entered as a Not ready profile; a new machine in which nothing was entered leaves nothing behind

### DLG-CAM-05 Relief { #dlg-cam-05 }

**Kind:** Panel · **Use cases:** [UC-CAM-02](#uc-cam-02) · **Status:** draft

**Purpose.** A few choices turn a picture, or a body seen from one side, into a relief: a body that can be trimmed, joined, printed and exported. HackCAD has no cuts for reliefs yet, so a milling job leaves it uncut, and the panel and the job say so. A relief has nothing to do with the height map of a circuit board ([[DLG-CAM-06]]).

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/model"
@Screen(title: "flying toaster — HackCAD", id: "DLG-CAM-05", device: .wide)

struct SliderRow: View {
  var name: String
  var value: Int
  var text: String
  var body: some View {
    VStack(alignment: .leading, spacing: 4) {
      Text(name)
      HStack(spacing: 8) { Slider(value: value, maximum: 100).frame(width: 136); LineEdit(text).frame(width: 70) }
    }
  }
}

AppWindow(type: "3D print", selected: "Top face of Plaque selected", hint: "Click a face to put it there · Enter adds the relief · Esc cancels") tools: {
  PrintTools(); ToolButton("Relief", checked: true)
} left: {
  LeftPanel(shelves: ["Hardware", "Electronics"]) { TreeWidgetItem("Plaque").selected() }
} viewport: {
  ZStack { Viewport(picture: "DLG-CAM-05/relief.svg", cube: "shared/cube-iso.svg") }.id("E6")
} right: {
  Label("Relief")
  VBoxLayout(alignment: .leading, spacing: 9) {
    HStack(alignment: .top, spacing: 6) {
      VStack(alignment: .leading, spacing: 8) {
        HStack(spacing: 6) { PushButton("Choose image", default: false); PushButton("From a model") }
        HStack(spacing: 10) {
          Image("DLG-CAM-05/toaster-grey.svg").resizable().frame(width: 96, height: 66)
          VStack(alignment: .leading, spacing: 4) { Text("toaster.png").bold(); Text("320 × 220 pixels"); Text("8-bit").foregroundStyle(.secondary) }
        }
        PushButton("Save depth picture…")
      }
      .frame(maxWidth: .infinity, alignment: .leading).id("E1").ref("F-CAM-7.AC1")
      Callout(1)
    }
    HStack(alignment: .top, spacing: 6) {
      VStack(alignment: .leading, spacing: 6) {
        FormLayout { FormRow("Width") { LineEdit("160 mm") } }
        CheckBox("Keep the shape of the picture", checked: true)
        FormLayout { FormRow("Height") { Text("110 mm") } }
      }
      .frame(maxWidth: .infinity).id("E2")
      Callout(2)
    }
    HStack(alignment: .top, spacing: 6) {
      FormLayout {
        FormRow("Maximum depth") { LineEdit("10 mm") }
        FormRow("Base") { LineEdit("9 mm") }
        FormRow("Stock thickness") { LineEdit("") }
      }
      .frame(maxWidth: .infinity).id("E3")
      Callout(3)
    }
    HStack(spacing: 6) {
      HStack(spacing: 12) { Text("High is"); RadioButton("White", checked: true); RadioButton("Black") }.frame(maxWidth: .infinity, alignment: .leading).id("E4")
      Callout(4)
    }
    HStack(alignment: .top, spacing: 6) {
      VStack(alignment: .leading, spacing: 8) {
        SliderRow(name: "Smoothing", value: 0, text: "")
        SliderRow(name: "Edge fade", value: 0, text: "")
      }
      .frame(maxWidth: .infinity).id("E5")
      Callout(5)
    }
    HStack(alignment: .top, spacing: 6) {
      FormLayout {
        FormRow("Place") { Text("On the picked face") }
        FormRow("Direction") { ComboBox(items: ["Up", "Down"], currentText: "Up") }
      }
      .frame(maxWidth: .infinity).id("E8")
      Callout(8)
    }
    Text("This picture has 256 levels, so steps of 0.04 mm may show. Smoothing hides them.")
    Text("HackCAD has no cuts for reliefs yet: a milling job leaves it uncut. It can be printed or exported.")
    Spacer()
    HStack(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("Create relief", default: true).id("E7"); Callout(7) }
  }
  .padding(6).frame(maxHeight: .infinity)
} history: {
  Step(label: "Body"); Step(label: "Wings"); Step(label: "Slots"); Step(label: "Plaque")
  RollbackBar()
}
```

**States.**

- state empty: no source yet → "Choose a grayscale picture, or use a model"
- state coarse: an 8-bit image gives visible steps → "This picture has 256 levels, so steps of 0.04 mm may show. Smoothing hides them."
- state too deep: depth plus base is more than the stock → red field and "Leaves nothing below the carving", with both thicknesses
- state unreadable: the file cannot be read → "HackCAD can read PNG, JPEG and TIFF pictures", or what else is wrong with it, with the name of the file
- state from a model: → the sizes of the model, "True scale" that brings them back, and the share of the surface that is not carved because it lies under an overhang
- state rounded: the relief is more than 0.05 mm off the picture somewhere → by how much, and on what share of the area

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Source | file or body | "Choose image" (PNG, JPEG or TIFF, also dropped on the view) or "From a model" with "Body" and "Seen from"; then a small picture of the heights, its name, size and "8-bit" or "16-bit", and "Save depth picture…", a PNG with 16 bits |
| Width and height | image shape | "Keep the shape of the picture" is ticked, and the height follows from the width; without it both are typed |
| Maximum depth and base | member | Depth of the deepest point, and the thickness left below it; "Stock thickness" may be left empty, and then it is not checked |
| High is | member | "White" or "Black" |
| Smoothing and edge fade | member | Sliders with values in mm |
| Preview | the relief | The relief where it will be, updated while values change |
| Create relief | - | Adds the body, and says that HackCAD cannot mill it yet |
| Place | the face that was clicked, or none | "At the origin", "On the picked face" or "Around the picked face", with a cross that leaves the face; "Direction" is "Up" or "Down" |

</div>

**Entry and exit.**

- entry: Relief in the CAM toolbar, last in the Model toolbar of every project type, or found with Search tools, with a face selected or not; it opens in the Model workspace
- A colour picture is turned to grey, and the panel says so
- A click on a flat or a round face puts the relief there; on a round one it lies around the place of the click
- Picking the relief in the history opens the same panel with its values

### DLG-CAM-06 Height map { #dlg-cam-06 }

**Kind:** Dialog · **Use cases:** [UC-CAM-03](#uc-cam-03) · **Status:** draft

**Purpose.**

Measures the copper before a shallow cut, with or without a probe.

**As built (#101).** The dialog stays open beside the window, so that the member can go between the machine and the computer. Numbers, colours and places are those of the side that is being cut: after the board is turned over, the other side has a map of its own. Heights are measured from Z zero on the copper, a raised place is above zero. Z has to be set again after a bit change; this does no harm at the same spot, and at another one it makes every cut too deep or too shallow, so the spot is named. A height that stands out is asked about because −0.05 typed in inches is −1.27 mm. When all or many heights are typed in the wrong unit, they agree with each other, so they are also compared with the zero, where the copper is at 0, and with their neighbours. A wrong sign on all heights cannot be seen, so the sign is written down. An answer that was meant for the points of another grid is refused, and the dialog takes no height while it waits for the new grid. No machine that HackCAD ships with is marked as having a probe, because none of them was tried with one, so the method is Touch off by hand there and the probe steps do not appear.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/cam"
@Screen(title: "Height map", id: "DLG-CAM-06", device: .fit, chrome: "windows", window: "dialog")

VStack(alignment: .leading, spacing: 16) {
  Text("Use the bit that will cut the isolation, with the spindle off. Set X, Y and Z zero first, and do not move the board until the isolation is cut. The heights of setup Top count from one spot, its Z zero: top, front-left corner, at X0 Y0. Mark it. Set Z only there and always in the same way: before you measure, after every bit change and before the cut. Copper that lies lower than the zero is a minus number.").id("E6")
  HStack(alignment: .top, spacing: 20) {
    VStack(alignment: .leading, spacing: 10) {
      HStack(spacing: 8) { Text("Map").bold(); Callout(5); Spacer(); AmberLine(text: "11 of 15 points").frame(width: 130) }
      VStack(alignment: .leading, spacing: 8) {
        Image("DLG-CAM-06/map.svg").resizable().frame(width: 560, height: 330)
        HStack(spacing: 24) { Text("Highest: point 8, +0.47 mm"); Text("Lowest: point 1, −0.04 mm") }
      }
      .id("E5")
    }
    VStack(alignment: .leading, spacing: 14) {
      HStack(spacing: 8) {
        HStack(spacing: 8) { Text("Columns"); SpinBox(value: 5).frame(width: 56); Text("Rows"); SpinBox(value: 3).frame(width: 56) }.id("E1")
        Callout(1)
      }
      HStack(spacing: 8) { HStack(spacing: 8) { Text("Method"); Text("Touch off by hand").bold(); Text("Readings in"); Text("mm").bold() }.id("E2").ref("F-CAM-6.AC5"); Callout(2) }
      StateCaption(text: "When a height stands out:")
      HStack(spacing: 8) {
        VStack(alignment: .leading, spacing: 6) {
          Text("Point 8 is 0.45 mm higher than the points around it suggest. It is 0.47 mm, entered in mm. Measure it again, or confirm it if it is right.")
          PushButton("Point 8 is right")
        }.id("E8")
        Callout(8)
      }
      StateCaption(text: "When the heights do not fit the zero, or are far from it:")
      PushButton("These heights are right")
      StateCaption(text: "When they were entered in another unit than the one of the machine:")
      Text("All 15 heights were entered in inches, but the machine works in mm. Point 5, for example: -0.05 in is -1.27 mm. Were they really read in inches? If not, enter them again in mm. If they were, confirm it.")
      PushButton("They were read in inches")
      HStack(spacing: 8) { Text("Setup Top: the side that is up when the job begins.").id("E9"); Callout(9) }
      HStack(alignment: .top, spacing: 8) {
        VStack(alignment: .leading, spacing: 10) {
          Text("Move to point 12: X 27 mm, Y 53 mm. Lower the bit until it just touches the copper. Type the Z you read. Raise the bit before you move on.")
          HStack(spacing: 8) { Text("Point 12"); LineEdit("0.06").state(.focused).frame(width: 90); PushButton("Next point", default: true) }
        }
        .padding(10).frame(maxWidth: .infinity, alignment: .leading).background(.surface).border(.blue).cornerRadius(3).id("E4")
        Callout(4)
      }
      Divider()
      StateCaption(text: "On a machine with a probe, the method is Probe and the steps are:")
      HStack(alignment: .top, spacing: 8) {
        VStack(alignment: .leading, spacing: 8) {
          HStack(spacing: 8) { Text("1"); PushButton("Save probe file…") }
          HStack(spacing: 8) { Text("2"); Text("Run it") }
          HStack(spacing: 8) { Text("3"); PushButton("Load results…") }
        }
        .frame(maxWidth: .infinity, alignment: .leading).id("E3")
        Callout(3)
      }
    }
    .frame(width: 320)
  }
  HStack(spacing: 8) { PushButton("Clear the heights"); PushButton("Turn off height map"); Spacer(); PushButton("Close") }.id("E7")
}
.padding(16)
```

**States.**

- state incomplete: points are missing → "11 of 15 points" and posting stays blocked while the height map is on
- state suspicious: a point is more than 1.5 mm from zero → "Point 7 is 2.4 mm low. Measure it again.", in the unit of the reading, and the value is not taken
- state dropped: the zero, the blank, the machine or the area that is cut changed → no point counts any more, and the reason stands where the guide is
- state hindered: a point lies beside the blank, too near to a clamp or a pin, or on or next to a place that is cut away before → it is named with the reason, and another number of columns or rows is asked for; with a height at a place that is cut away there is no G-code
- state no probe file: the machine has a probe, and its file cannot be made → the reason stands at the probe steps, and touching off by hand stays possible
- state stands out: a height differs by more than 0.3 mm from what the points around it suggest, or by more than 0.5 mm from a neighbour → the point is ringed in the map and named with what was typed and its unit, and there is no G-code until it is confirmed (E8) or measured again
- state does not fit the zero: the heights at the zero of the job, or nearest to it, are too far from 0, or all points are known and one is more than 0.6 mm from 0 → the height is named with what was typed and its unit, in one question for all heights, and there is no G-code until the heights are confirmed (E8) or measured again
- state another unit: all points are known and some were entered in another unit than the one of the machine → before any other question it is asked whether they were really read in it, with one height in both units, and there is no G-code until that is confirmed (E8) or they are entered again

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Grid | board size | Columns and rows, 5 × 3 by default and from 2 × 2 to 20 × 20, over the area that the isolation cuts; the points are drawn over its outline with their numbers. Another grid drops what was measured |
| Method | machine profile | "Touch off by hand"; "Probe" stands above it, and is chosen, if the machine has one and its profile knows the moves for it. Beside it is the unit the readings are in, mm or in, which starts as the unit of the machine |
| Probe steps | generated file | "Save probe file…", run it, then "Load results…", with a reminder to test the contact by hand first and not to resume a file that stopped because a point was not touched but to raise the bit by hand first; the results are X, Y and Z in each line, in this order |
| Manual steps | guide | "Move to point ‹n›: X ‹x›, Y ‹y›. Lower the bit until it just touches the copper. Type the Z you read. Raise the bit before you move on." with "Next point"; X and Y are what the machine shows at the point. A refused reading stays in the field with its point |
| Map | measured values | Coloured map with the numbers shown, the count as "‹n› of ‹n› points", and the highest and the lowest point; a click on a point chooses it to measure it again |
| Before you measure | fixed text | That the bit of the isolation is used with the spindle off, that X, Y and Z zero are set first, that the board is not moved until the isolation is cut, at which spot alone Z is set, before measuring, after every bit change and before the cut, what to do when that spot cannot be touched, and that lower copper is a minus number, or a plus number on a machine whose Z counts down |
| Actions | map | "Clear the heights" drops all that was measured, "Turn off height map" (I2) and "Close"; closing keeps the heights in the job |
| Confirm | states S6, S7 and S8 | "Point ‹n› is right" accepts a height that stands out as it was read, and "These heights are right" heights that do not fit the zero or are far from it, and "They were read in inches" or "They were read in mm" the unit; any change of a height asks again |
| Side | setup | The setup, the side that lies up in it and how the blank was turned, above the manual steps and the probe steps, so that nobody measures or loads the other side |

</div>

**Entry and exit.**

- entry: Height map in SCR-CAM-05: On opens it, and so does Measure the copper there
- Turn off height map removes the block, and the isolation is cut flat
- Enter in the reading does the same as Next point, and the next point that is not measured is chosen

### DLG-CAM-07 Import copper layers { #dlg-cam-07 }

**Kind:** Panel · **Use cases:** — · **Status:** draft

**Purpose.**

A board drawn in another program becomes a part with copper on it, and a job in one action. Every value the files do not hold is asked here, with the usual one filled in, and the size is shown so that a wrong unit is seen before anything is cut.

**What cannot be read is said.** Copper that HackCAD does not read would be cut away. So E3 names what a file has beyond filled shapes and lines, and stops the job when that may be copper, such as a hatch or a clip path. It also names every hole without copper, and says when a bottom fits the holes both ways. Then only the member can compare E5 with the drawing.

A file can draw a hole as a ring with a wide line. Then nobody but the member knows which edge of the line is the hole, so a list stands below the file with the question, and the findings name the first ring with its three sizes. The list is not there when the lines are thin.

Copper of nothing but closed lines has the same kind of question: the lines are traces, or the edges of copper that the file does not fill. The list below that file asks it. When the lines are wider than a pen, they are traces, and the findings say so. The list is there for a change.

The files stay as they are: the project keeps what was read. A changed file is imported again as a new board. What was chosen about the lines of a layer is kept with the board, and a file of the same name is read the same way; the list shows it and can be changed.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/cam"
@Screen(title: "night-light — HackCAD", id: "DLG-CAM-07", device: .wide)

AppWindow(tab: "CAM", type: "Electronics", units: "mm · 0.01", hint: "The size below tells whether the unit is right") tools: {
  CamTools(); ToolButton("Import copper layers")
} left: {
  Label("Job").bold()
  Text("No job yet").foregroundStyle(.secondary).padding(.horizontal, 6)
  Spacer()
} viewport: {
  Viewport(picture: "SCR-CAM-05/board.svg", cube: "shared/cube-top.svg")
} right: {
  Label("Import copper layers")
  VBoxLayout(alignment: .leading, spacing: 10) {
    HStack(spacing: 6) { Text("Files of the board").bold(); Callout(1) }
    FormLayout {
      FormRow("Top copper:") { HStack(spacing: 4) { PushButton("top.svg"); Text("×") } }
      FormRow("Lines of the top:") { ComboBox("Traces") }
      FormRow("Bottom copper:") { PushButton("Choose a file…") }
      FormRow("Holes:") { HStack(spacing: 4) { PushButton("holes.dxf"); Text("×") } }
      FormRow("Size of the holes:") { ComboBox("Inside the line") }
      FormRow("Board outline:") { HStack(spacing: 4) { PushButton("outline.svg"); Text("×") } }
      FormRow("Unit of the files:") { ComboBox("Millimetres") }
      FormRow("Thickness:") { LineEdit("1.6 mm") }
      FormRow("Copper:") { LineEdit("0.035 mm") }
      FormRow("Machine:") { ComboBox("Shapeoko 3 XL") }
    }
    .id("E1").ref("F-CAM-8.AC1")
    HStack(alignment: .top, spacing: 6) {
      VStack(alignment: .leading, spacing: 4) {
        Text("60 × 40 mm")
        Text("14 pieces of copper on the top")
        Text("Holes: 12 × 0.9 mm, 30 × 1 mm")
      }
      .frame(maxWidth: .infinity, alignment: .leading).id("E2")
      Callout(2)
    }
    HStack(alignment: .top, spacing: 6) {
      VStack(alignment: .leading, spacing: 4) {
        Image("DLG-CAM-07/copper.svg").resizable().frame(width: 200, height: 134)
        Text("Top copper, seen from above").font(.caption).foregroundStyle(.secondary)
      }
      .frame(maxWidth: .infinity, alignment: .leading).id("E5")
      Callout(5)
    }
    HStack(alignment: .top, spacing: 6) {
      Text("Milling circuit board makes fine glass dust: use dust extraction and a fitting dust mask, and do not blow or sweep it off.").font(.caption).foregroundStyle(.secondary).frame(maxWidth: .infinity, alignment: .leading).id("E6")
      Callout(6)
    }
    Spacer()
    HStack(alignment: .top, spacing: 6) {
      VStack(alignment: .leading) { RedLine(text: "The board outline is not closed. A gap of 0.3 mm is at 12, 40. Close it in the program that made the file.") }.frame(maxWidth: .infinity).id("E3").ref("F-CAM-8.AC5")
      Callout(3)
    }
    HStack(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("Make the job", default: true).id("E4"); Callout(4) }
  }
  .padding(6).frame(maxHeight: .infinity)
} history: {
  Step(label: "Case")
  RollbackBar()
}
```

**States.**

- state no files: → "Choose the board outline, and the copper of one side or of both."

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Files of the board | files | A row each for "Top copper", "Bottom copper", "Holes" and "Board outline" with "Choose a file…" or the file's name and a cross that leaves the layer out; "The bottom is drawn as seen from below" once a bottom is chosen; "Lines of the top" and "Lines of the bottom" below the copper when its file has nothing but closed lines, with "Traces" and "Edges of copper"; "Size of the holes" below the holes when they are drawn as rings with a line that changes their size, with "Inside the line", "Middle of the line" and "Outside the line"; "Unit of the files" when a file does not name one; "Thickness" (1.6 mm), "Copper" (0.035 mm) and "Machine" |
| What the files hold | files | The size of the board, how many pieces of copper each side has and the holes counted by size, before anything is made |
| Findings | files | What is wrong, by layer and place, such as an outline that is not closed, or holes drawn as wide rings, whose size has to be chosen, or copper of closed thin lines, which can be traces or edges; what is only worth knowing stands below it |
| Make the job | - | Puts the board into the project and plans the isolation, the holes and the outline in their order; off while E3 names something wrong or files are missing |
| Picture | files | One side of the copper as lines, with the outline and the holes, and below it "Top copper, seen from above" or "Bottom copper, seen from above through the board"; the bottom as soon as one is chosen, because that is the side that can be the wrong way round |
| Dust | fixed text | "Milling circuit board makes fine glass dust: use dust extraction and a fitting dust mask, and do not blow or sweep it off." |

</div>

**Entry and exit.**

- entry: Import copper layers in the CAM toolbar; Escape cancels

### SCR-CAM-01 CAM workspace { #scr-cam-01 }

**Kind:** Workspace · **Use cases:** [UC-CAM-01](#uc-cam-01), [UC-CAM-02](#uc-cam-02) · **Status:** draft

**Purpose.**

The place where a job is built. The setup list stands in the properties panel, so that the model and its parts stay in reach on the left. It is the story of the job from first cut to last. Clicking the blank picks nothing: the part inside it can be selected as in the Model tab.

**As built (#91).** The tools of the job stand in one line below the setups (E10), so that a member can lay out the bits before starting. Since #96 the overview says when the posted files no longer match the job.

**As built (#92).** A new job already lists what the model asks to be cut, in a safe order; each cut waits for its bit. The list is narrow: the whole line of a cut, with its bit and state, is on hover and in the line below when the cut is selected. The mark for "out of date" (S4) comes with the simulation (#95).

**As built (#93).** Every cut from the top has a toolpath and a tool of its own, now also spot drilling, tapping and countersinking. There is no tool for peck drilling, because Drill lifts a deep hole's chips out by itself. Relief makes a body (DLG-CAM-05) and needs no job; it has no toolpath yet, and a job names it as uncut (#98).

**As built (#425).** A setup counts on what the setups before leave of the blank. That is an assumption, because the program does not know what was really cut. So the setup says what has to be cut first and how thick the blank is then (S8).

**As built (#427).** All cuts of the setups before count together, not only one over the whole face. Sometimes the program cannot tell how thick the blank is, for example when only a strip at one edge stands higher. Then the line says so, and asks to measure instead of naming a number that may be wrong (S8).

**As built (#94).** Pin holes have a toolpath now: they go through the blank and 6 mm into the board under it. They are the first cut of the first setup and appear with the first setup that turns the blank. Setup sheet opens a preview of the pages (SCR-CAM-04).

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/cam"
@Screen(title: "router-table-top — HackCAD", id: "SCR-CAM-01", device: .wide)

AppWindow(tab: "CAM", type: "Woodworking", selected: "Pocket · T-track slots selected", hint: "Each operation came from a model feature · click one to review it") tools: {
  HBoxLayout(spacing: 4) { CamTools() }.id("E1").ref("F-CAM-2.AC1")
  Callout(1)
} left: {
  Label("Model tree")
  TreeWidget {
    TreeWidgetItem("Table top").selected()
  }
  .frame(maxHeight: .infinity)
} viewport: {
  ZStack(alignment: .bottomLeading) {
    ZStack { ZStack { ZStack { Viewport(picture: "SCR-CAM-01/viewport.svg", cube: "shared/cube-iso.svg") }.id("E5") }.id("E6") }.id("E7")
    VStack(alignment: .leading, spacing: 6) {
      VStack(alignment: .leading, spacing: 8) {
        Text("Change setup…")
        Text("Export side as DXF…")
        Text("Export side as SVG…")
        Text("Delete")
      }
      .padding(8).frame(width: 150).background(.surface).border(.separator).id("E8").ref("F-CAM-1.AC6")
      Callout(8)
    }
    .padding(.bottom, 242)
  }
} right: {
  HBoxLayout(spacing: 6) { Label("Job").bold(); Callout(2) }
  HBoxLayout(spacing: 4) { Text("Shapeoko 3 XL · 21 × 15 in ·"); Text("✓ fits").foregroundStyle(.green).bold() }.padding(.horizontal, 6).padding(.bottom, 4).id("E2").ref("F-CAM-1.AC1")
  HBoxLayout(spacing: 6) { Label("Setups").bold(); Callout(3); Spacer(); Label("State"); Callout(4) }
  VStack(alignment: .leading, spacing: 0) {
    SetupRow(name: "Setup A · top")
    OpRow(name: "1 Pin holes", bit: "T3 · 1/8 in flat")
    OpRow(name: "2 Pocket · T-track slots", bit: "T1 · 1/4 in flat upcut", selected: true)
    OpRow(name: "3 Contour · bit opening", bit: "T1 · 1/4 in flat upcut")
    OpRow(name: "4 Drill · screw holes", bit: "T3 · 1/8 in flat")
    VStack(spacing: 0) { OpRow(name: "5 Countersink · screws", bit: "T5 · 82° countersink", state: "Needs a bit") }.id("E4")
    OpRow(name: "6 Engrave · fence scale", bit: "T2 · 60° V-bit", state: "Calculating")
    SetupRow(name: "Setup B · bottom, flipped on X")
    OpRow(name: "7 Pocket · recess", bit: "T1 · 1/4 in flat upcut")
    OpRow(name: "8 Contour · outline, tabs", bit: "T1 · 1/4 in flat upcut")
    Spacer()
  }
  .frame(maxWidth: .infinity, maxHeight: .infinity).background(.surface).border(.separator).id("E3").ref("F-CAM-1.AC4")
  HBoxLayout(spacing: 6) {
    VStack(alignment: .leading, spacing: 4) {
      Text("T1 1/4 in flat upcut · T2 60° V-bit · T3 1/8 in flat · T5 82° countersink").font(.caption)
      Text("Tool numbers skip from T3 to T5").font(.caption).foregroundStyle(.orange)
      PushButton("Renumber tools")
    }
    .id("E10")
    Spacer(); Callout(10)
  }
  HBoxLayout(spacing: 4) { PushButton("Plan a cut"); PushButton("Cuts from the model"); PushButton("Change"); PushButton("New job"); PushButton("Delete"); Spacer(); Callout(9) }.id("E9")
} history: {
  Step(label: "Stock: 3/4 in MDF"); Step(label: "Table top"); Step(label: "Pocket: slots"); Step(label: "Bit opening"); Step(label: "Screw holes"); Step(label: "Fence scale"); Step(label: "Pocket: recess")
  RollbackBar()
}
```

**States.**

- state empty: no job → "No job yet. A job tells HackCAD which machine and blank you are using · click Job setup" with a Job setup button
- state ready: job and toolpaths exist → setups listed and toolpaths drawn
- state calculating: toolpaths are being made → spinner on the affected rows; the rest stays usable
- state out of date: the model or job changed after simulation → an amber line "Changed since the last simulation" with Simulate
- state problem: an operation cannot be made → red triangle, a one-line reason and a button that opens the operation
- state machine missing: no library holds the job's machine → "This machine is not in your library. Choose another one in Job setup." below the job line
- state no operations: a job without an operation → one line below the setup list: "No cuts yet. Plan a cut chooses what to cut, the bit and the speeds."; shapes that only the other side reaches are named, with Add setup as the way to them
- state earlier cuts count: a setup before makes the blank thinner, cuts the zero away or takes tabs off → an amber line above that of the selected cut while the setup or one of its cuts is chosen, such as "Cut first what comes before: Face in setup A takes 3 mm off the blank. This setup counts on the 12 mm that are left."; several cuts that do it together are named together; where the thickness cannot be told, the line says why, on which thickness the setup counts, how thin or thick the blank may be and "Measure it before you cut."; the blank in the view has the thickness that the setup counts on

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| CAM toolbar | fixed | Job setup, Add setup, Face, Pocket, Contour, Spot, Drill, Bore, Tap, Countersink, Engrave, V-carve, Relief, Simulate, Post G-code, Setup sheet, and Import copper layers in an Electronics project; tools that need a job are unavailable until one exists, with the reason on hover. Each cut takes what is selected in the view; Relief is not built yet and says on hover that it comes in a later version |
| Job line | job | Machine name, blank size and a fit mark, such as "Shapeoko 3 XL · 21 × 15 in · fits" |
| Setup list | job's setups and operations | Setup A, Setup B, each with the side that is up and its flip; operations in running order with number, name, bit and state; drag to reorder where the order is safe; right-click for Change cut…, Move up, Move down, Turn off or Turn on, and Delete |
| Operation state mark | simulation and toolpath state | Ready (check mark) with its time, Calculating (spinner), Needs a bit (amber circle), Problem (red triangle), Out of date (clock) |
| Zero marker | job zero | Three-colour axes with the word Zero at the chosen point on the stock; drag it to another corner, edge middle or centre |
| Stock outline | job stock | Translucent blank around the part, with its size on hover |
| Toolpaths | operations | Blue lines for cuts and dotted lines for moves above the stock; with an operation selected the others are faded and amber crosses mark where its bit does not get in; with a setup selected all of its paths are drawn at full strength |
| Export side | setup | In a setup's right-click menu: Change setup…, Export side as DXF…, Export side as SVG… and Delete; the drawing has the side as seen from above, with a layer per depth and the pins on one of their own |
| Job buttons | job | Below the setup list Plan a cut, and Cuts from the model while shapes that this side reaches have no cut yet, with a line that counts them; Change, New job and Delete; the time, the notes and the problem of the selected cut in one line above them; with more than one job, a list of the jobs above the job line |
| Tools of the job | job | Below the setup list, each bit that the cuts use with its number, such as T1 1/4 in flat upcut; with a gap in the numbers the line which are skipped and Renumber tools; when the job was posted before that, the line that the posted files no longer match and have to be posted again |

</div>

**Entry and exit.**

- entry: the CAM tab (Ctrl/Cmd+4); a face selected in Model is already selected for a new operation; a new job gets the cuts of its model at once
- A double-click on an operation, Enter, its menu, or Plan a cut opens SCR-CAM-02; Job setup opens DLG-CAM-01; Add setup and Change setup… open DLG-CAM-02
- Simulate opens SCR-CAM-03; Post G-code opens DLG-CAM-03
- Moving an operation that must come first (pin holes) or last (the outline) is refused with the reason, such as "The outline is cut last, while the blank still holds the part."
- A setup that is the only one of its job cannot be deleted; the reason is on hover

### SCR-CAM-02 Operation panel { #scr-cam-02 }

**Kind:** Panel · **Use cases:** [UC-CAM-01](#uc-cam-01), [UC-CAM-02](#uc-cam-02), [UC-CAM-06](#uc-cam-06) · **Status:** draft

**Purpose.**

One operation at a time, with the recommended bit, its reason and its numbers together.

**As built (#91).** A cut is planned before the app can make a toolpath: a member chooses the kind of cut, types what the bit has to do and gets a bit with a reason, or is told what a different bit changes. The numbers stand below the presets all the time, because a bit breaks through a number that nobody looked at. They come from the makers' published data; the app says so, and that nobody has cut with them here and nobody has measured the machine.

**As built (#92).** A pocket and a contour take their sizes from the shape of the part, so that nobody types a depth that the model knows. The path is drawn once the cut is added, and is worked out beside the window; the panel says how deep, in how many layers and how long, and where the bit does not get in. Sizes that come from a parameter are not marked in purple.

**As built (#93).** Every cut from the top takes its sizes from the model. A cut that cannot be made safely has no path, and the reason stands in the panel: a bit that cannot cut downwards where it would have to, a hole deeper than the bit cuts, a hole for a tap that nothing has drilled before. What can be made but not quite as drawn is made with an amber line, such as a V-carve with a spot narrower than the tip. A drill of another size can be saved, and has no path until the member accepts the difference.

**As built (#423).** The depth has one starting place, the top of the blank as it lies on the machine, and the panel names it below the number. A member can put a caliper or the touch plate there before anything is cut. The line also tells how deep the cut is in the part, because that is the number on the drawing. Before, the panel showed the depth from the top of the blank and took a typed one from the top of the part, so typing the shown number gave a deeper cut when the blank was thicker.

**As built (#425).** The top of the blank is the one that the setups before leave. The line under the depth then also names what has to be cut first, because the number is wrong on a blank that was not faced yet.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/cam"
@Screen(title: "Operation panel", id: "SCR-CAM-02", device: .fit)

HStack(alignment: .top, spacing: 16) {
  ZStack { Image("SCR-CAM-02/outline.svg").resizable().frame(width: 530, height: 790) }
  VStack(alignment: .leading, spacing: 10) {
    HStack(alignment: .top, spacing: 6) {
      VStack(alignment: .leading, spacing: 6) {
        Text("Pocket").bold()
        FormLayout {
          FormRow("Cut") { ComboBox(items: ["Pocket"], currentText: "Pocket") }
          FormRow("Name") { LineEdit("Pocket") }
        }
        Text("Clears a closed shape down to a flat floor").foregroundStyle(.secondary)
      }
      .frame(maxWidth: .infinity).id("E1")
      Callout(1)
    }
    HStack(alignment: .top, spacing: 6) {
      FormLayout {
        FormRow("") { Text("Cuts 1 shape(s) of the model.") }
        FormRow("") { PushButton("Use selection") }
        FormRow("Narrowest place") { LineEdit("3/4") }
        FormRow("Inside corner") { LineEdit("") }
        FormRow("Depth") { LineEdit("5/8") }
        FormRow("") { Text("Counted from the top of the blank as it lies on the machine. The part begins 1/4 in lower, so this is 3/8 in into the part.").foregroundStyle(.secondary) }
        FormRow("Stepover") { LineEdit("40 %") }
      }
      .frame(maxWidth: .infinity).id("E2")
      Callout(2)
    }
    HStack(alignment: .top, spacing: 6) {
      FormLayout { FormRow("Material") { ComboBox(items: ["Softwood"], currentText: "Softwood") } }.frame(maxWidth: .infinity).id("E9")
      Callout(9)
    }
    HStack(alignment: .top, spacing: 6) {
      VStack(alignment: .leading, spacing: 6) {
        BitCard(picture: "SCR-CAM-06/bit-flat.svg", name: "1/4 in flat upcut", note: "B3 · 1/4 in flat upcut")
        PushButton("Use this tool"); PushButton("Choose another")
      }
      .frame(maxWidth: .infinity).id("E3").ref("F-CAM-3.AC1")
      Callout(3)
    }
    HStack(alignment: .top, spacing: 6) { Text("It is the largest bit that fits the narrowest place, 3/4 in wide, and it reaches the depth of 5/8 in; upcut flutes lift the chips out.").frame(maxWidth: .infinity, alignment: .leading).id("E4"); Callout(4) }
    HStack(alignment: .top, spacing: 6) {
      VStack(alignment: .leading, spacing: 6) {
        HStack(spacing: 10) { RadioButton("Gentle"); RadioButton("Normal", checked: true); RadioButton("Fast") }
        FormLayout {
          FormRow("Spindle speed") { LineEdit("21000 rpm") }
          FormRow("Feed") { LineEdit("75.0 in/min") }
          FormRow("Plunge feed") { LineEdit("22.5 in/min") }
          FormRow("Depth per pass") { LineEdit("1/4") }
          FormRow("") { Text("3 passes").foregroundStyle(.secondary) }
          FormRow("Chip load") { Text("0.0012 in") }
        }
        Text("Nobody has cut with these numbers here yet. They come from the makers of the bits, and the limits from the published data of the machine, not from measuring yours. Start with Gentle on a piece of scrap.").font(.caption).foregroundStyle(.secondary)
      }
      .frame(maxWidth: .infinity).id("E5").ref("F-CAM-3.AC4")
      Callout(5)
    }
    HStack(spacing: 6) { Spacer(); HStack(spacing: 6) { PushButton("Cancel"); PushButton("Add cut", default: true) }.id("E10"); Callout(10) }
  }
  .padding(8).frame(width: 290).border(.separator)
  VStack(alignment: .leading, spacing: 10) {
    StateCaption(text: "When no bit in the library suits:")
    VStack(alignment: .leading, spacing: 10) {
      Text("Countersink").bold()
      FormLayout {
        FormRow("Hole") { LineEdit("3/16") }
        FormRow("Screw head") { LineEdit("3/8") }
        FormRow("Angle") { LineEdit("82") }
      }
      HStack(alignment: .top, spacing: 6) {
        VStack(alignment: .leading, spacing: 8) {
          Text("No 82° countersink at least 0.385 in wide in the space library.").foregroundStyle(.orange)
          Text("A 90° V-bit leaves the screw head about 0.01 in proud.")
          PushButton("Use 90° V-bit · Safe choice")
          PushButton("Choose from the library")
          PushButton("Add bit")
        }
        .frame(maxWidth: .infinity, alignment: .leading).id("E6").ref("F-CAM-3.AC3")
        Callout(6)
      }
    }
    .padding(8).frame(width: 290).border(.separator)
    StateCaption(text: "When the drill has another size than the hole:")
    VStack(alignment: .leading, spacing: 10) {
      Text("Drill").bold()
      FormLayout {
        FormRow("Hole") { LineEdit("0.236") }
        FormRow("Depth") { LineEdit("25/32") }
        FormRow("") { Text("Counted from the top of the blank as it lies on the machine. The bit goes 1/32 in out below the blank.").foregroundStyle(.secondary) }
        FormRow("Below the blank") { LineEdit("1/32") }
      }
      AmberLine(text: "The hole is 0.236 in wide and this drill 1/4 in: 0.014 in too wide.")
      CheckBox("Use this drill all the same")
    }
    .padding(8).frame(width: 290).border(.separator)
    StateCaption(text: "For a contour, and for a bit that does not get in everywhere:")
    VStack(alignment: .leading, spacing: 10) {
      HStack(alignment: .top, spacing: 6) {
        VStack(alignment: .leading, spacing: 6) {
          FormLayout { FormRow("Side") { ComboBox(items: ["Outside", "Inside", "On the line"], currentText: "Outside") } }
          CheckBox("Tabs", checked: true)
          FormLayout {
            FormRow("Number of tabs") { SpinBox(value: 4) }
            FormRow("Tab width") { LineEdit("1/4") }
            FormRow("Tab height") { LineEdit("3/32") }
          }
        }
        .frame(maxWidth: .infinity).id("E7")
        Callout(7)
      }
      HStack(alignment: .top, spacing: 6) {
        VStack(alignment: .leading, spacing: 6) {
          AmberLine(text: "The bit does not fit in 1 corner")
          PushButton("Use a smaller bit")
        }
        .frame(maxWidth: .infinity, alignment: .leading).id("E8").ref("F-CAM-2.AC6")
        Callout(8)
      }
    }
    .padding(8).frame(width: 290).border(.separator)
  }
}
.padding(16)
```

**States.**

- state ready: a bit is chosen and the path is made → path drawn, and depth from the top of the blank, number of layers and time for this operation shown
- state needs a bit: nothing suitable → E6 replaces E3
- state problem: no safe path → red reason, such as "The slot is 5 mm wide and this bit is 6.35 mm"
- state no published number: the bit has no chip load for the material → no feed is shown and the panel asks for the chip load; without a published depth it asks for a depth and says to start shallow

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Name and kind of cut | operation | The first field chooses the kind and the second gives it a name, which is such as "Pocket" until one is typed; one line below explains the kind in plain words, such as clearing a closed shape down to a flat floor |
| What the cut asks and its depth | operation | The depth, and for each kind what its bit has to do: narrowest place, inside corner, hole, screw head, angle or line width. Use selection takes the faces that are selected in the view, a line says how many shapes the cut has, and the sizes come from the model; a typed value replaces the model's for this operation, and Reset to model gives it back. The depth, shown and typed, counts from the top of the blank as it lies on the machine; a line below it says so and, where the part begins lower, by how much and how deep the cut is in the part, such as "Counted from the top of the blank as it lies on the machine. The part begins 1/4 in lower, so this is 3/8 in into the part."; it also says when the bit goes on below the blank, that a V-carve goes less deep where the shape is narrow, and what has to be cut first when a setup before makes the blank thinner, or that its thickness is not certain and has to be measured. The depth of a countersink and of engraved lines follows from their width and the angle of the bit and is only to be read. A contour also has its side (Outside, Inside, On the line), a pocket and a facing their stepover, a facing also its number of passes, and a drilled, bored or tapped hole how far the bit goes on below the blank where the hole goes through. A drill of another size than the hole is named with the difference, such as "The hole is 0.236 in wide and this drill 1/4 in: 0.014 in too wide.", and makes no path until "Use this drill all the same" is ticked; another bit takes the tick away |
| Recommended bit | tool library | Picture, shop name such as "1/4 in flat upcut", and below it drawer and kind, such as "B3 · 1/4 in flat upcut", with "Use this tool" and "Choose another" |
| Why line | recommendation | One sentence that names the limit that decided, such as "It is the largest bit that fits the narrowest place, 3/4 in wide, and it reaches the depth of 3/8 in; upcut flutes lift the chips out." |
| How fast | presets, bit, material and machine | "Gentle", "Normal" and "Fast", and below them always shown and editable: spindle speed, feed, plunge feed and depth per pass (for a tap the feed follows from its pitch and the spindle speed), with the number of passes and the chip load; "Normal" takes the chip load of the bit for the material, "Gentle" 0.7 times and "Fast" 1.25 times it; a feed above the published one says so below it, such as "Fast: 25 % above the published feed, which is 100.1 in/min at this spindle speed."; a value held back says "Limited by the machine" and which; a number that nobody published is asked for; below them where the numbers come from, and that nobody has cut with them yet |
| Missing bit card | recommendation | "No 82° countersink at least 0.385 in wide in the space library.", for each bit that could stand in its effect, such as "A 90° V-bit leaves the screw head about 0.01 in proud.", with "Use 90° V-bit · Safe choice", "Choose from the library", where any bit can be taken, and "Add bit" |
| Tabs | contour only | On, number, width and height; the app spaces them evenly and out of the corners. Without tabs a line says that the part comes loose. Dragging them along the outline is not built |
| Cannot reach | geometry and bit | Amber line and marks in the viewport where the bit does not fit, with the narrowest width, and Use a smaller bit, which looks for one that gets in |
| Material | job | What the bit cuts, for all cuts of the job: as the stock, or one of the materials that the bits have numbers for; without one there is no feed |
| OK and Cancel | operation | Add cut for a new one, Save for one that exists, and Cancel; an operation can be kept without a bit and then needs one |

</div>

**Entry and exit.**

- entry: Plan a cut, or an operation of the setup list opened by double-click, Enter or its menu; a cut of the toolbar, with what is selected in the view
- Enter applies; Escape restores the values from before the panel was opened
- After a substitution, "Tool numbers skip from T4 to T6" offers Renumber tools in the job list
- Another preset takes the typed numbers away; an emptied number is worked out again; one that the machine cannot do is refused with its limit, and the last one stays
- Choose another and Add bit open SCR-CAM-06; Add bit with the sizes that the cut needs filled in

### SCR-CAM-03 Simulation { #scr-cam-03 }

**Kind:** Panel · **Use cases:** [UC-CAM-01](#uc-cam-01), [UC-CAM-02](#uc-cam-02), [UC-CAM-03](#uc-cam-03), [UC-CAM-05](#uc-cam-05), [UC-CAM-06](#uc-cam-06) · **Status:** draft

**Purpose.** The preview for CAM. A member should be able to see the cut, the time and the problems on one screen.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/cam"
@Screen(title: "router-table-top — HackCAD", id: "SCR-CAM-03", device: .wide)

AppWindow(tab: "CAM", type: "Woodworking", selected: "Nothing selected", hint: "Drag the scrubber to any move · Space plays and pauses") tools: {
  CamTools(on: "Simulate")
} left: {
  Label("Model tree")
  TreeWidget {
    TreeWidgetItem("Table top").selected()
  }
  .frame(maxHeight: .infinity)
} viewport: {
  CamPicture(picture: "SCR-CAM-03/simulation.svg", cube: "shared/cube-iso.svg", height: 574)
  HStack(alignment: .center, spacing: 8) {
    VStack(spacing: 4) { Image("SCR-CAM-03/scrubber.svg").resizable().frame(width: 866, height: 60) }.id("E2").ref("F-CAM-4.AC1")
    Callout(2)
  }
  .padding(.top, 4)
  HStack(spacing: 8) {
    HStack(spacing: 6) {
      PushButton("Play"); PushButton("Step")
      Text("Speed").padding(.leading, 14)
      PushButton("1×"); PushButton("10×", checked: true); PushButton("50×"); PushButton("Fit to 30 s")
    }
    .id("E1")
    Callout(1)
    Spacer()
    Text("Setup A · 2 Pocket: slots · 8:45")
  }
  .padding(6)
} right: {
  Label("Simulation")
  VBoxLayout(alignment: .leading, spacing: 6) {
    HStack(alignment: .top, spacing: 6) {
      VStack { RedLine(text: "3 problems. Posting is blocked.") }.frame(maxWidth: .infinity).id("E5").ref("F-CAM-4.AC2")
      Callout(5)
    }
    HStack(spacing: 6) { Text("Findings").bold(); Callout(4) }
    VStack(alignment: .leading, spacing: 0) {
      VStack(alignment: .leading, spacing: 2) { Text("▲ Gouge").bold(); Text("2 Pocket · Setup A · 1.0 mm too deep") }
        .foregroundStyle(.white).padding(7).frame(maxWidth: .infinity, alignment: .leading).background(.blue)
      VStack(alignment: .leading, spacing: 2) { HStack(spacing: 4) { Text("▲").foregroundStyle(.red); Text("Uncut material").bold() }; Text("7 Pocket · Setup B · 0.5 mm left") }
        .padding(7)
      Divider()
      VStack(alignment: .leading, spacing: 2) { HStack(spacing: 4) { Text("▲").foregroundStyle(.red); Text("Rapid move through stock").bold() }; Text("8 Contour · Setup B · 2.0 mm deep") }
        .padding(7)
    }
    .frame(maxWidth: .infinity).background(.surface).border(.separator).id("E4").ref("F-CAM-4.AC6")
    HStack(spacing: 6) { Text("Run time").bold(); Callout(3); Spacer() }
    VStack(alignment: .leading, spacing: 4) {
      HStack { Text("Setup A"); Spacer(); Text("31 min") }
      HStack { Text("Setup B"); Spacer(); Text("18 min") }
      HStack { Text("Total").bold(); Spacer(); Text("31 min + 18 min").bold() }
    }
    .frame(maxWidth: .infinity).id("E3")
    HStack(spacing: 6) { Text("Finished size").bold(); Callout(6) }
    VStack(alignment: .leading, spacing: 5) {
      HStack { Text("").frame(maxWidth: .infinity, alignment: .leading); Text("Reached").frame(width: 70); Text("Asked").frame(width: 66) }.foregroundStyle(.secondary)
      HStack { Text("Slot width").frame(maxWidth: .infinity, alignment: .leading); Text("0.750 in").frame(width: 70); Text("3/4 in").frame(width: 66) }
      HStack { Text("Slot depth").frame(maxWidth: .infinity, alignment: .leading); Text("▲ 0.414 in").bold().foregroundStyle(.red).frame(width: 70); Text("3/8 in").frame(width: 66) }
      HStack { Text("Pin holes").frame(maxWidth: .infinity, alignment: .leading); Text("0.250 in").frame(width: 70); Text("1/4 in").frame(width: 66) }
    }
    .padding(7).frame(maxWidth: .infinity).background(.surface).border(.separator).id("E6")
    HStack(spacing: 6) { Text("What this simulation does not know").bold(); Callout(7) }
    VStack(alignment: .leading, spacing: 4) {
      Text("Whether the bit bends or runs out of true, and whether the part comes loose.")
      Text("How fast your machine speeds up: 400 mm/s² is assumed.")
    }
    .frame(maxWidth: .infinity).id("E7")
    HStack(spacing: 6) { Text("Good to know").bold(); Callout(8) }
    VStack(alignment: .leading, spacing: 4) { Text("2 Pocket · Setup A: inside corners stay round, as the bit is.") }.frame(maxWidth: .infinity).id("E8")
    Spacer()
    PushButton("Post G-code")
    PushButton("Close")
  }
  .padding(6).frame(maxHeight: .infinity)
} history: {
  Step(label: "Stock: 3/4 in MDF"); Step(label: "Table top"); Step(label: "Pocket: slots"); Step(label: "Bit opening"); Step(label: "Screw holes"); Step(label: "Fence scale"); Step(label: "Pocket: recess")
  RollbackBar()
}
```

**States.**

- state not run: no simulation for the current job → the stock uncut, "Not simulated", and Simulate, or the reason why it cannot be simulated yet
- state running: checks are being made → progress and Cancel; the result line stays empty until it is complete
- state clean: no findings and nothing left to do → E5 with a check mark; nothing of the simulation blocks Post G-code in DLG-CAM-03
- state findings: one or more → E4 sorted by time, and posting blocked
- state out of date: the job changed → the old picture is greyed with "Changed since this simulation" and Simulate again

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Playback | simulation | One button for Play and Pause, Step to the end of the next tool move, speed 1×, 10×, 50× or Fit to 30 s, and beside them the setup, operation and time that are shown |
| Scrubber | simulation time | One line under the view for the whole job, divided by operation and setup; findings are marked on it |
| Run time | estimate | Per setup and in total, such as "31 min + 18 min" |
| Findings list | simulation | Kind, operation, setup and size, such as "Gouge · 2 Pocket · Setup A · 1.0 mm too deep" |
| Result line | simulation | "0 warnings. Ready to post." with a check mark, "3 problems. Posting is blocked." with a red triangle, or "0 warnings, but not ready to post" with what is still to do, such as the grip that nobody confirmed |
| Finished size | simulation and model | For fitted holes and finished faces, the size reached beside the size asked for |
| What it does not know | simulation | Under "What this simulation does not know", with every result, also a clean one: what was not looked at and what was assumed |
| Notes | simulation | Under "Good to know": what is no problem but worth reading, such as inside corners that stay round |

</div>

**Entry and exit.**

- entry: Simulate in the toolbar. The panel stands where the job stood, and Close shows the job again and keeps the result
- Clicking a finding moves the scrubber to its move, turns the view to it, draws the place in red with hatching, and selects the operation
- A cancelled or failed simulation counts as not run
- Post G-code above Close opens DLG-CAM-03; when something is in the way, that dialog says what

### SCR-CAM-04 Setup sheet { #scr-cam-04 }

**Kind:** Printed page · **Use cases:** [UC-CAM-05](#uc-cam-05) · **Status:** draft

**Purpose.**

Carries the whole procedure to the machine, on one page when the job fits: two setups and eight bits do.

**As built (#96).** The sheet is made from the same answer as the files, so the two cannot disagree. After files were saved it names those files, also when the names were changed because older ones were there. Before that it says that the files are not saved yet. A dry run and a real run have different sheets. The box for a circuit board came with #100.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/cam"
@Screen(title: "Setup sheet", id: "SCR-CAM-04", device: .fit)

HStack(alignment: .top, spacing: 20) {
  VStack(alignment: .leading, spacing: 12) {
    HStack(alignment: .top, spacing: 8) {
      VStack(alignment: .leading, spacing: 3) {
        Text("Setup sheet · router-table-top · Job 1").font(.title2).bold()
        Text("Shapeoko 3 XL · 14 Dec 2026 · Blank 21 × 15 in · Member: ____________________")
        Text("DRY RUN").font(.largeTitle).bold()
        Text("These files run in air above the blank, with the spindle off. They cut nothing.")
        Text("Nobody has checked the directions, units and lengths of this machine on the machine itself: no air-cut test confirms them. Run that test before you cut (Set up machine).").bold()
        Text("Files, in this order").bold()
        Text("1. router-table-top_A-DRYRUN.nc · 31 min")
        Text("2. router-table-top_B-DRYRUN.nc · 18 min")
      }
      .frame(maxWidth: .infinity, alignment: .leading).id("E1")
      Callout(1)
    }
    Text("Setup A").bold()
    HStack(alignment: .top, spacing: 18) {
      HStack(alignment: .top, spacing: 6) {
        VStack(alignment: .leading, spacing: 4) {
          Image("SCR-CAM-04/zero.svg").resizable().frame(width: 250, height: 182)
          Text("Free space needed from the zero: 21 in to the right (+X), 0 in to the left (-X), 15 in to the back (+Y), 0 in to the front (-Y), 1.774 in up (+Z), 3/4 in down (-Z).").frame(width: 250, alignment: .leading)
        }
        .id("E2").ref("F-CAM-5.AC6")
        Callout(2)
      }
      HStack(alignment: .top, spacing: 6) {
        VStack(alignment: .leading, spacing: 6) {
          Text("1. Fix the blank to the board. Keep clamps and screws away from what is cut and from the pin holes.")
          Text("2. With the spindle off, fit T3, 1/8 in flat, from drawer B1; touch off X and Y at the zero in the picture, then touch off Z on the top of the blank. Run router-table-top_A-DRYRUN.nc. It runs: Pocket slots.")
          Text("3. When the file stops for the bit: with the spindle off, fit T1, 1/4 in flat upcut, from drawer B3; touch off Z on the top of the blank again, and leave X and Y. Then go on. It runs: Bit opening, Pin holes.")
        }
        .frame(width: 420, alignment: .leading).id("E3")
        Callout(3)
      }
    }
    Text("Setup B").bold()
    HStack(alignment: .top, spacing: 18) {
      HStack(alignment: .top, spacing: 6) {
        VStack(alignment: .leading, spacing: 4) {
          Image("SCR-CAM-04/flip.svg").resizable().frame(width: 380, height: 129)
          Text("Turn the blank over so that the front edge goes to the back.").bold()
          Text("Pin holes line up")
        }
        .id("E4").ref("F-CAM-1.AC5")
        Callout(4)
      }
      VStack(alignment: .leading, spacing: 6) {
        Text("1. Take the blank off the board and put the pins into their holes in the board.")
        Text("2. Turn the blank over so that the front edge goes to the back. Put it on the two pins.")
        Text("3. Fix the blank to the board. Keep clamps and screws away from what is cut.")
        Text("4. With the spindle off, fit T1, 1/4 in flat upcut, from drawer B3; touch off X and Y at the zero in the picture, then touch off Z on the top of the blank. Run router-table-top_B-DRYRUN.nc. It runs: Pocket recess, Outline.")
      }
      .frame(maxWidth: .infinity, alignment: .leading)
    }
    HStack(alignment: .top, spacing: 18) {
      HStack(alignment: .top, spacing: 6) {
        VStack(alignment: .leading, spacing: 4) {
          HStack { Text("Bit").frame(width: 34, alignment: .leading); Text("Name").frame(width: 118, alignment: .leading); Text("Drawer").frame(width: 52, alignment: .leading); Text("Speed").frame(width: 78, alignment: .leading); Text("Sticks out").frame(width: 66, alignment: .leading) }.bold()
          ForEach([("T1", "1/4 in flat upcut", "B3", "18,000 rpm", "1 in"), ("T3", "1/8 in flat", "B1", "18,000 rpm", "7/8 in")]) { n, s, d, r, o in
            HStack { Text(n).frame(width: 34, alignment: .leading); Text(s).frame(width: 118, alignment: .leading); Text(d).frame(width: 52, alignment: .leading); Text(r).frame(width: 78, alignment: .leading); Text(o).frame(width: 66, alignment: .leading) }
          }
        }
        .id("E5")
        Callout(5)
      }
      HStack(alignment: .top, spacing: 6) {
        VStack(alignment: .leading, spacing: 4) {
          Text("Safety check").bold()
          Text("☐ Eye and ear protection on")
          Text("☐ Clamps and screws clear of the path")
          Text("☐ Emergency stop within reach, and somebody at it for the whole run")
          Text("☐ Another person present for a first run")
          Text("☐ Spindle switched off, and left off for the whole dry run")
          Text("☐ HackCAD cannot see where the blank lies on the machine, or the clamps: look before you start")
        }
        .padding(8).frame(maxWidth: .infinity, alignment: .leading).border(.black, width: 2).id("E6")
        Callout(6)
      }
    }
  }
  .padding(30).frame(width: 816, height: 1056, alignment: .top).foregroundStyle(.black).background(.white).border(.separator)
  VStack(alignment: .leading, spacing: 10) {
    HStack(spacing: 6) { Text("Setup sheet").bold(); Callout(7) }
    VStack(alignment: .leading, spacing: 10) {
      FormLayout { FormRow("Paper") { ComboBox(items: ["Letter", "A4"], currentText: "Letter") } }
      Text("1 page")
      Text("The sheet belongs to the files that you saved last.")
      HStack(spacing: 8) { PushButton("Print"); PushButton("Close", default: true) }
    }
    .id("E7")
    Divider()
    StateCaption(text: "When the job cannot be posted, there is no Print and the sheet begins with:")
    Text("NOT READY TO RUN").font(.title2).bold()
    Text("This job has not been simulated to its end. Simulate it first.")
    Divider()
    StateCaption(text: "A job with an isolation has one more box below the safety check:")
    VStack(alignment: .leading, spacing: 4) {
      Text("For a circuit board").bold()
      Text("☐ The blank lies flat, and its thickness is measured if Z is not zeroed on the copper")
      Text("☐ Glass dust: extraction on and a fitting dust mask; do not blow or sweep it off")
      Text("☐ Afterwards: test with a meter that no nets touch before you put power on the board")
    }
    .padding(8).frame(maxWidth: .infinity, alignment: .leading).border(.black, width: 2)
  }
  .frame(width: 220)
}
.padding(20)
```

**States.**

- state too long: the job does not fit one page → it goes on on the next page, and every page has its number
- state blocked: the job cannot be posted → "NOT READY TO RUN" at the top of the sheet, with what is in the way, and Print is absent
- state machine untested: no air-cut test confirms the machine → a sentence in bold below the title that nobody has checked its directions, units and lengths on the machine itself, and to run that test before cutting

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Title | job and files | Project, job, machine, date and size of the blank, and a line for the member; the files in the order they run with their run times; "DRY RUN" in large letters when the files are dry-run files, with "These files run in air above the blank, with the spindle off. They cut nothing." |
| Zero picture | job | For each setup the blank from above as it lies in the setup, with the zero marked, its edges named and the pins where they stand; below it "Free space needed from the zero" to the right, left, back and front, up and down |
| Steps | job, machine and files | Numbered, for each setup: turn the blank and put it on the pins, fix it to the board, fit each bit from its drawer with the spindle off, touch off or let the machine measure, and which file runs which cuts; they follow the way the machine takes its files |
| Flip step | setup | Three pictures, before, halfway and after, with the front edge marked, and the sentence of DLG-CAM-02 with the result of the pin check below it; as a step "Turn the blank over so that the front edge goes to the back. Put it on the two pins." |
| Bits | job tools | Number, name, drawer, spindle speed and how far it sticks out |
| Safety check | fixed text and profile | Eye and ear protection, clamps and screws clear of the path, emergency stop within reach with somebody at it for the whole run, another person present for a first run, when the spindle is switched by hand, and that HackCAD cannot see the blank on the machine or the clamps; for a job with an isolation a second box "For a circuit board": the blank flat and measured, dust extraction and a mask, and the nets tested with a meter afterwards |
| Print | - | Letter or A4, with the pages shown and their number, Print and Close; it says whether the sheet belongs to the files that were saved last |

</div>

**Entry and exit.**

- entry: Setup sheet in the toolbar, or after saving in DLG-CAM-03

### SCR-CAM-05 Board milling { #scr-cam-05 }

**Kind:** Panel · **Use cases:** [UC-CAM-03](#uc-cam-03) · **Status:** draft

**Purpose.**

The whole board sequence, made in one action and still open to change.

**As built (#100).** The sequence (E2) is the list of the job that every machining job has, and a click on an isolation opens E3 and E4 beside it. A board comes from files, through Import copper layers (DLG-CAM-07). "Before you cut" (E7) stands below the values of every isolation, because a calculation cannot know whether the blank is flat or the files are right.

**As built (#125).** Mill this board (SCR-ELEC-02) makes the same kind of job from a board of the project, and the source (E1) links the two. The paths that are shown always belong to the board as it is now. Whether they were looked at is another question, so after an edit the job counts as out of date until Update job is clicked, and until then it cannot be posted. Undo back to the board of the job makes it current again. Nets that touch (E5) are named by the design check on the board and not here.

**As built (#101).** The height map (E6) belongs to the side that the isolation cuts, and a side with several isolations has one map. It is off until somebody turns it on, and the cut is then flat as before.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/cam"
@Screen(title: "retro-handheld — HackCAD", id: "SCR-CAM-05", device: .wide)

AppWindow(tab: "CAM", type: "Electronics", units: "mm · 0.01", selected: "2 Isolation · top selected", hint: "The bit goes around all copper. Test the nets with a meter before you put power on the board") tools: {
  CamTools(); ToolButton("Import copper layers")
} left: {
  Label("Job").bold()
  HBoxLayout(spacing: 4) { Text("Shapeoko 3 XL · 180 × 95 mm ·"); Text("✓ fits").foregroundStyle(.green).bold() }.padding(.horizontal, 6).padding(.bottom, 4)
  HBoxLayout(spacing: 6) { Label("Sequence").bold(); Callout(2) }
  VStack(alignment: .leading, spacing: 0) {
    SetupRow(name: "Setup A · top")
    OpRow(name: "1 Drill · pin holes", bit: "T4 · 1/4 in drill")
    OpRow(name: "2 Isolation · top", bit: "T1 · 30° V-bit", state: "Problem", selected: true)
    SetupRow(name: "Setup B · flip with pins")
    OpRow(name: "3 Isolation · bottom", bit: "T1 · 30° V-bit")
    OpRow(name: "4 Drill · 0.8 mm, 47 holes", bit: "T2 · 0.8 mm drill")
    OpRow(name: "5 Drill · 3.2 mm, 4 holes", bit: "T3 · 1/16 in flat")
    OpRow(name: "6 Contour · outline, tabs", bit: "T3 · 1/16 in flat")
    Spacer()
  }
  .frame(maxWidth: .infinity, maxHeight: .infinity).background(.surface).border(.separator).id("E2").ref("F-CAM-8.AC2")
} viewport: {
  Viewport(picture: "SCR-CAM-05/board.svg", cube: "shared/cube-top.svg")
} right: {
  Label("Board milling")
  VBoxLayout(alignment: .leading, spacing: 10) {
    HStack(spacing: 6) { Text("Source").bold(); Callout(1) }
    VStack(alignment: .leading, spacing: 6) {
      Text("From the board Main board · linked")
      PushButton("Go to the board")
    }
    .frame(maxWidth: .infinity, alignment: .leading).id("E1").ref("F-CAM-8.AC1")
    HStack(spacing: 6) { Text("Isolation").bold(); Callout(3) }
    VStack(alignment: .leading, spacing: 8) {
      BitCard(picture: "SCR-CAM-06/bit-v30.svg", name: "30° V-bit, 0.1 mm tip", note: "drawer C2")
      FormLayout {
        FormRow("Depth:") { LineEdit("0.09 mm") }
        FormRow("Passes:") { SpinBox(value: 3) }
        FormRow("Overlap:") { LineEdit("50%") }
      }
      Link("Choose another", destination: "#")
      Text("3 passes · clears 0.31 mm")
    }
    .frame(maxWidth: .infinity).id("E3")
    HStack(spacing: 6) { Text("Narrow gaps").bold(); Callout(4) }
    VStack(alignment: .leading, spacing: 8) {
      AmberLine(text: "2 gaps are narrower than the bit's 0.15 mm cut")
      VStack(alignment: .leading, spacing: 2) { Text("Gap 1 · 0.12 mm wide, the bit cuts 0.15 mm"); Text("Gap 2 · 0.14 mm wide, the bit cuts 0.15 mm") }
      PushButton("Use 10° engraver: it cuts 0.12 mm wide")
    }
    .frame(maxWidth: .infinity, alignment: .leading).id("E4").ref("F-CAM-8.AC3")
    HStack(spacing: 6) { Text("Touching nets").bold(); Callout(5) }
    VStack(alignment: .leading, spacing: 8) {
      RedLine(text: "SDA touches 5V")
    }
    .frame(maxWidth: .infinity, alignment: .leading).id("E5")
    HStack(spacing: 6) { Text("Height map").bold(); Callout(6) }
    VStack(alignment: .leading, spacing: 8) {
      HStack(spacing: 12) { RadioButton("Off"); RadioButton("On", checked: true) }
      Text("11 of 15 points. No G-code for this setup until all points are measured.")
      PushButton("Measure the copper…")
    }
    .frame(maxWidth: .infinity, alignment: .leading).id("E6")
    HStack(alignment: .top, spacing: 6) {
      VStack(alignment: .leading, spacing: 4) {
        Text("The widths are right only for heights that were measured with this bit and this zero, a bit with the tip that is entered, and a blank that does not move afterwards.")
        Text("HackCAD checks the moves against the copper of your board, not that the circuit does what you want. Test with a meter that no nets touch before you put power on the board.")
        Text("Milling circuit board makes fine glass dust: use dust extraction and a fitting dust mask, and do not blow or sweep it off.")
      }
      .font(.caption).foregroundStyle(.secondary).frame(maxWidth: .infinity, alignment: .leading).id("E7")
      Callout(7)
    }
    Spacer()
  }
  .padding(6).frame(maxHeight: .infinity)
} history: {
  Step(label: "Case"); Step(label: "Main board"); Step(label: "Route"); Step(label: "Battery door")
  RollbackBar()
}
```

**States.**

- state no board: opened from CAM with nothing selected → Import copper layers (DLG-CAM-07) opens
- state linked: the board changed → the paths shown follow the board, the simulation is marked out of date, and the job cannot be posted until Update job is clicked: "The milling job is older than the board. Update the job first."
- state link broken: the board was deleted → "The board of this job was deleted. Choose another board."; the operations stay for viewing and cannot be posted, and Choose another board lists the other milled boards, if there are any

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Source | board | For a board of the project "From the board ‹name› · linked" with Go to the board, and Update job when the board changed; a board from files is a part of the project, whose files Import copper layers (DLG-CAM-07) read, and has no such line. After an update it lists what the update changed by itself, such as new places of the pins or a depth that goes through a thicker board, until the next update. It stands above the sequence and above the values of an isolation |
| Sequence | job | Isolation top, flip with pins, isolation bottom, drill passes by size, outline with tabs; sides appear only when they exist |
| Isolation | V-bit | Bit with "Choose another", then "Depth", "Passes", "Overlap" and the speeds, each change worked out at once, with the resulting width, such as "‹n› passes · clears ‹width›" |
| Narrow gaps | board and bit | "‹n› gaps are narrower than the bit's ‹width› cut", marked on the board and listed with their widths; a button names the finer bit or the smaller depth that fits, if there is one; Go to the board is at the source (E1), and the board view marks the same gaps |
| Touching nets | board | "SDA touches 5V", with Go to the board. Not built here: the design check on the board names nets that touch, and no job is made or updated before they are apart |
| Height map | machine profile | Off or On, for the side of this isolation; while it is on, the points measured so far as "‹n› of ‹n› points", that there is no G-code before all are measured, what is asked about the heights, which of them was measured where the blank is cut away before, or why the heights were dropped, and "Measure the copper…", which opens the height map (DLG-CAM-06) again |
| Before you cut | fixed text | That the widths are right only for a flat blank, the tip that is entered and Z zeroed on the copper, or with the height map on only for heights measured with this bit and this zero and a blank that does not move afterwards; that the moves are checked against the copper read from the files and not against the member's drawing, or for a board of the project against its copper and not whether the circuit does what is wanted, so the nets are tested with a meter before power; and the dust |

</div>

**Entry and exit.**

- entry: Import copper layers in the CAM toolbar, or Mill this board on a board; the isolation opens when its job is made, and by a click on it in the job

### SCR-CAM-06 Tool library { #scr-cam-06 }

**Kind:** Panel · **Use cases:** [UC-CAM-01](#uc-cam-01) · **Status:** draft

**Purpose.**

Lists what is in the drawers, so that a member can match the screen to the bit in their hand.

**As built (#91).** HackCAD does not know which bits a space has. The starter set below the drawers holds bits whose makers publish their sizes and speeds, and it is never shown as owned; a bit moves up when somebody has found it in a drawer and added it. The tools of the job and the buttons stay in view below the lists, because in a long editor nobody would find them. What is typed for a bit and not saved is gone when another one is chosen.

**As built (#93).** A V-bit has the width of its tip and a tap its pitch, because the depth of a fine line and the feed of a tap follow from them. A V-bit without a tip width counts as sharp, and the cut says so. The starter set has no drill, countersink or tap yet, and no speeds for taps: a member adds their own.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/cam"
@Screen(title: "Tool library", id: "SCR-CAM-06", device: .fit, chrome: "windows", window: "dialog")

struct LibRow: View {
  var picture: String
  var name: String
  var place: String
  var kind: String
  var size: String
  var flutes: String
  var selected: Bool = false
  var body: some View {
    HStack(spacing: 8) {
      Image(picture).resizable().frame(width: 18, height: 30)
      Text(name).bold().frame(width: 170, alignment: .leading)
      Text(place).frame(width: 130, alignment: .leading)
      Text(kind).frame(width: 110, alignment: .leading)
      Text(size).frame(width: 80, alignment: .leading)
      Text(flutes).frame(width: 46, alignment: .leading)
    }
    .foregroundStyle(selected ? .white : .primary)
    .padding(.horizontal, 8).padding(.vertical, 4)
    .background(selected ? .blue : .surface)
  }
}
struct LibHead: View {
  var place: String
  var body: some View {
    HStack(spacing: 8) {
      Text("").frame(width: 18)
      Text("Shop name").frame(width: 170, alignment: .leading)
      Text(place).frame(width: 130, alignment: .leading)
      Text("Type").frame(width: 110, alignment: .leading)
      Text("Diameter ▴").frame(width: 80, alignment: .leading)
      Text("Flutes").frame(width: 46, alignment: .leading)
    }
    .bold().padding(.horizontal, 8).padding(.vertical, 5).background(.background)
  }
}

VStack(alignment: .leading, spacing: 10) {
HStack(alignment: .top, spacing: 18) {
  VStack(alignment: .leading, spacing: 10) {
    HStack(spacing: 8) {
      Text("Space bits").bold(); Callout(1)
      Spacer()
      Label("Type"); ComboBox(items: ["All types"], currentText: "All types").frame(width: 110)
      Label("Size"); ComboBox(items: ["All sizes"], currentText: "All sizes").frame(width: 110)
    }
    VStack(alignment: .leading, spacing: 0) {
      LibHead(place: "Drawer")
      LibRow(picture: "SCR-CAM-06/bit-tapered.svg", name: "1/16 in tapered ball", place: "C1", kind: "Tapered ball", size: "1/16 in", flutes: "2")
      LibRow(picture: "SCR-CAM-06/bit-small.svg", name: "1/8 in flat", place: "B1", kind: "Flat", size: "1/8 in", flutes: "2")
      LibRow(picture: "SCR-CAM-06/bit-v30.svg", name: "30° V-bit, 0.1 mm tip", place: "C2", kind: "V-bit", size: "1/8 in", flutes: "1")
      LibRow(picture: "SCR-CAM-06/bit-flat.svg", name: "1/4 in flat upcut", place: "B3", kind: "Flat, upcut", size: "1/4 in", flutes: "2", selected: true)
      LibRow(picture: "SCR-CAM-06/bit-v60.svg", name: "60° V-bit", place: "A1", kind: "V-bit", size: "1/2 in", flutes: "2")
      LibRow(picture: "SCR-CAM-06/bit-v90.svg", name: "90° V-bit", place: "A2", kind: "V-bit", size: "1/2 in", flutes: "2")
      LibRow(picture: "SCR-CAM-06/bit-surf.svg", name: "1 in surfacing", place: "B5", kind: "Surfacing", size: "1 in", flutes: "2")
    }
    .border(.separator).id("E1").ref("F-CAM-3.AC1")
    HStack(spacing: 8) { Text("All bits").bold(); Callout(2) }.padding(.top, 6)
    Text("The starter set of HackCAD, from the data of the makers. It does not say what your space has: open a drawer, compare the bit, then add it.").font(.caption).foregroundStyle(.secondary)
    VStack(alignment: .leading, spacing: 0) {
      LibHead(place: "Drawer")
      LibRow(picture: "SCR-CAM-06/bit-ball.svg", name: "Carbide 3D #202", place: "Not in the space", kind: "Ball", size: "1/4 in", flutes: "2")
      LibRow(picture: "SCR-CAM-06/bit-small.svg", name: "Carbide 3D #274Z", place: "Not in the space", kind: "Flat, upcut", size: "1/8 in", flutes: "1")
      LibRow(picture: "SCR-CAM-06/bit-flat.svg", name: "Whiteside RD2075", place: "Not in the space", kind: "Flat, downcut", size: "1/4 in", flutes: "2")
    }
    .border(.separator).id("E2")
  }
  .frame(width: 618)
  HStack(alignment: .top, spacing: 6) {
    ScrollView {
      VStack(alignment: .leading, spacing: 10) {
        Text("1/4 in flat upcut").bold()
        FormLayout {
          FormRow("Shop name") { LineEdit("1/4 in flat upcut") }
          FormRow("Drawer") { LineEdit("B3") }
          FormRow("") { CheckBox("The bit is there", checked: true) }
          FormRow("Type") { ComboBox(items: ["Flat"], currentText: "Flat") }
          FormRow("Cut") { ComboBox(items: ["Upcut"], currentText: "Upcut") }
          FormRow("Sizes in") { ComboBox(items: ["in"], currentText: "in") }
          FormRow("Diameter") { LineEdit("1/4") }
          FormRow("Cutting length") { LineEdit("3/4") }
          FormRow("Reach") { LineEdit("3/4") }
          FormRow("Shank") { LineEdit("1/4") }
          FormRow("Flutes") { SpinBox(value: 3) }
          FormRow("Numbers for") { ComboBox(items: ["Softwood"], currentText: "Softwood") }
          FormRow("Chip load") { LineEdit("0.00119") }
          FormRow("Depth per pass") { LineEdit("0.25") }
          FormRow("Spindle speed") { LineEdit("21,000") }
        }
        Text("Speeds from Carbide 3D, Shapeoko 3 Feeds & Speeds, checked 2026-12-28.").font(.caption).foregroundStyle(.secondary)
        Text("Nobody has cut with these numbers here yet. Compare the bit in your hand with the sizes above.").font(.caption).foregroundStyle(.secondary)
      }
    }
    .frame(width: 290).id("E3")
    Callout(3)
  }
}
HStack(spacing: 10) {
  VStack(alignment: .leading, spacing: 4) {
    Text("T1 1/4 in flat upcut · T2 60° V-bit · T3 1/8 in flat · T5 90° V-bit")
    Text("Tool numbers skip from T3 to T5").foregroundStyle(.orange)
  }
  Spacer()
  PushButton("Renumber tools")
}
.id("E4").ref("F-CAM-3.AC5")
Callout(4)
HStack(spacing: 8) {
  PushButton("Add bit"); PushButton("Remove"); Spacer(); Text("Keep in"); ComboBox(items: ["My library", "Space library"], currentText: "My library").frame(width: 110)
  PushButton("Save"); PushButton("Close"); PushButton("Use this bit", default: true)
}
.id("E5")
Callout(5)
}
.padding(16)
```

**States.**

- state empty: no space library is connected → the built-in bits are shown with "Connect the space library to see what is in the drawers: Settings, Files, Space folder."
- state invalid: an edited value is impossible → the field says why, such as "The cutting length cannot be longer than the reach"
- state unreachable: the space folder does not answer → the copy on this computer is shown with its day, or that there is none yet

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Space bits | space library and the member's own | Shop name, drawer, type, diameter and flutes, with a picture; filter by type and size above the table |
| All bits | starter set | The same list for bits that nobody has added, marked "Not in the space"; above it the line that this is the starter set of HackCAD, from the data of the makers, and does not say what the space has |
| Bit editor | bit | "Shop name", "Drawer", "The bit is there", "Type", "Cut", the unit of the sizes, "Diameter", angle, corner radius, width of the tip (a V-bit) or pitch (a tap) where the type has one, "Cutting length", "Reach", "Shank", "Flutes", and for each material "Chip load", "Depth per pass" and "Spindle speed"; below them where the sizes and speeds come from and when that was read |
| Job tools | job | The numbers of this job, such as T1 1/4 in flat upcut, with "Renumber tools" and, when they have a gap, a line such as "Tool numbers skip from T3 to T5" |
| Buttons | bit | Add bit, Remove, Keep in with My library or Space library, Save (Add to library for a bit of the starter set), Close, and Use this bit when the library was opened for a cut; always in view, only E3 scrolls |

</div>

**Entry and exit.**

- entry: Choose another in SCR-CAM-02, or Settings ▸ Tool library
- Add bit in SCR-CAM-02 opens the editor with the size and angle that the operation needs already filled in
- A bit of the starter set can be used for a cut only after somebody added it to a library, so that others know that it is there

## UX requirements

### UXR-CAM-001 The safe choice is the default { #uxr-cam-001 }

The pattern Safe by default from the UX design (SRC-16#p33), made testable for CAM.

| | Statement |
|---|---|
| C1 | Where a choice can hurt someone or damage a machine, the safe choice MUST be the default, and the other choice MUST say in its own words what will happen. |
| C2 | A blocked action MUST list every reason at once, each with a button that opens the place to fix it. |
| C3 | The interface MUST NOT offer a way to post past a block. |
| V1 | Walk each CAM dialog with only the Enter key: no file that cuts is ever written on a first job. |

### UXR-CAM-002 Shop words are explained where they are used { #uxr-cam-002 }

Most members meet these words for the first time in this workspace.

| | Statement |
|---|---|
| C1 | Zero, Stock margin, every operation name, Passes, Overlap, Chip load and Bitsetter MUST have an explanation of one sentence, shown on hover and on keyboard focus. |
| C2 | The interface SHOULD say bit, not tool or cutter, when it means the thing in the collet. |
| V1 | Focus each named term with the keyboard and read its explanation. |
