# CAM workspace

## Use cases

### UC-CAM-01 Set up and simulate a two-sided job { #uc-cam-01 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-CAM-01](#scr-cam-01), [DLG-CAM-01](#dlg-cam-01), [SCR-CAM-02](#scr-cam-02), [SCR-CAM-06](#scr-cam-06), [DLG-CAM-02](#dlg-cam-02), [SCR-CAM-03](#scr-cam-03) | — |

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
| All personas | — | — | [SCR-CAM-01](#scr-cam-01), [DLG-CAM-05](#dlg-cam-05), [SCR-CAM-02](#scr-cam-02), [SCR-CAM-03](#scr-cam-03) | — |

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
| All personas | — | — | [SCR-CAM-05](#scr-cam-05), [DLG-CAM-06](#dlg-cam-06), [SCR-CAM-03](#scr-cam-03), [DLG-CAM-03](#dlg-cam-03) | — |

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

**Trigger.** The member chooses New machine in Job setup or Settings, or Finish setup on an incomplete profile.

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
| All personas | — | — | [DLG-CAM-01](#dlg-cam-01), [SCR-CAM-02](#scr-cam-02), [SCR-CAM-03](#scr-cam-03) | — |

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

## Screens

### DLG-CAM-01 Job setup { #dlg-cam-01 }

**Kind:** Panel · **Use cases:** [UC-CAM-01](#uc-cam-01), [UC-CAM-06](#uc-cam-06) · **Status:** draft

**Purpose.** Four choices describe the job. A machine that is not ready can still be used for planning, so a member can learn before the machine is measured.

**Mockup.** _To draw._

**States.**

- state no machine: no profile in the library → "Add your machine first" with New machine
- state does not fit: the blank is larger than the travel → "The blank is 40 × 15 in. The Shapeoko 3 XL can move 33 × 17 in."
- state machine not ready: an incomplete profile is chosen → "You can plan and simulate on this machine, but not post: travel Z is missing." with Finish setup
- state nothing to machine: the model has no machining feature → the job is made with an empty setup and "Add an operation from the toolbar"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Machine | profiles, space library first | Drop-down with "Ready" or "Not ready: travel missing" beside each name; New machine at the end |
| Stock | model, stock library | Part + margin (with the margin field, 1/2 in for wood projects), From the stock library, or Body (such as As-cast body) |
| Size line | stock and machine travel | Blank size and travel, with a check mark if it fits or a red triangle and both sizes if not |
| Zero | stock | Top or bottom and nine positions; the default is the top, front-left corner |
| Explanations | help text | On hover or focus. Zero: "The point on your blank where you touch off the bit. The machine measures everything from here." Stock margin: "Extra material around the part. It holds the tabs and the pins." |
| Workholding | model | Spoilboard and clamps, Vise with soft jaws, or Tape; then "Click the face that sits in the jaws" |
| Grip check | contact result | Green check "The jaws have enough contact", or an amber reason with I have checked the grip |
| Create job | - | Creates the job and setup A; unavailable while the blank does not fit |

</div>

**Entry and exit.**

- entry: Job setup in the toolbar; Escape cancels without creating a job
- Clicking a corner of the stock in the viewport sets the same value as the Zero field

### DLG-CAM-02 Add setup { #dlg-cam-02 }

**Kind:** Panel · **Use cases:** [UC-CAM-01](#uc-cam-01) · **Status:** draft

**Purpose.** The flip is the step most often done wrong at the machine, so it is shown, checked and later printed.

**Mockup.** _To draw._

**States.**

- state no room: the margin is too small for the pins → "The margin must be at least 12.4 mm for these pins" with Use this margin
- state pins wrong: E4 reports an error → the setup can be added, but posting stays blocked

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Flip | - | On X axis, On Y axis, or Same side up |
| Flip animation | stock and axis | The blank turns over in the viewport with front and back marked; Replay repeats it |
| Registration pins | job | Pin diameter (1/4 in), and two pins placed in the margin on the flip axis; they drag only along the axis |
| Pin check | both setups | "Pin holes line up" with a check mark, or "Pin 1 lands 1.0 in from its hole" with Put pins on the axis |
| Flip wording | axis | "Turn the blank over so that the front edge goes to the back", also printed on the setup sheet |
| Add setup button | - | Creates the setup, adds the pin holes first in the first setup and the outline last in the last |

</div>

**Entry and exit.**

- entry: Add setup in the toolbar; Escape cancels

### DLG-CAM-03 Post G-code { #dlg-cam-03 }

**Kind:** Dialog · **Use cases:** [UC-CAM-03](#uc-cam-03), [UC-CAM-05](#uc-cam-05) · **Status:** draft

**Purpose.** The last step before a machine. The dialog shows either what will be written or every reason why nothing can be.

**Mockup.** _To draw._

**States.**

- state blocked: at least one reason → "This job cannot be posted yet" with E5; Save files is absent, not just greyed
- state machine not ready: values are missing → "This machine's bit-change commands have not been set up" or "Travel Z is missing", with Finish setup
- state ready: no reasons → files listed and Save files available
- state saved: files written → names and folder, with Open folder and Print setup sheet
- state write error: the folder cannot be written → "Nothing was saved" with the cause and Change folder
- state older files: the job changed after posting → "The files from 14 Dec, 10:32 no longer match this job"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Machine and method | profile | "Shapeoko 3 XL · one file per setup, with a pause for each bit" |
| File list | job and profile | Names in running order with the setup, bits and run time |
| Summary preview | each file's header | Stock, zero, units, tools and flip for the selected file |
| Dry run | member and machine | Switch with "Runs the whole job in air, spindle off, 10 mm or more above the blank." On for a first job, with "On because this is your first job on this machine" |
| Reasons list | posting checks | Replaces E2 and E3 when posting is blocked; each line says what is wrong and has a button that opens the place to fix it |
| Folder | space setting | The space's CNC folder by default, with Change |
| Save files | - | Writes all the files, or none |
| The dry run went well | member | Check box shown after dry-run files were saved for this machine |

</div>

**Entry and exit.**

- entry: Post G-code in the toolbar or in SCR-CAM-03; it can always be opened, so that the reasons can be read
- Turning Dry run off before E8 is ticked asks "Cut for real on your first run?" with Keep dry run as the default and Cut for real as the other button
- If a file of the same name exists, Replace, Save with a new name and Cancel are offered

### DLG-CAM-04 Machine setup { #dlg-cam-04 }

**Kind:** Wizard · **Use cases:** [UC-CAM-04](#uc-cam-04) · **Status:** draft

**Purpose.** Asks for measured values instead of guesses, and proves them with a test that cannot cut.

**Mockup.** _To draw._

**States.**

- state incomplete: a required value is empty → Next unavailable; the field is marked with what to measure
- state correction: an axis or scale was corrected → "X has been flipped. Run the test again before using this machine."
- state units: the measured size is off by more than 5% → "The square is 1.97 mm instead of 50 mm. The units are probably wrong."
- state not ready: saved without bit-change commands → "You can plan and simulate with this machine, but not post"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Start from | profiles | Generic G-code machine, or Copy a machine |
| Travel X, Y, Z | member | Three lengths with the jog guide: "Move to one end, set the position to zero, move to the other end and type what you read" |
| Units and feeds | member | Millimetres or inches, then maximum feed for X and Y and for Z |
| Spindle | member | Lowest and highest speed, and "Who starts the spindle?": The G-code, or I switch it by hand |
| Bit changes | member | During the job, or One file per bit; then how Z is measured again: Bitsetter, or I touch off by hand |
| Bit-change commands | profile's template | Read-only summary; "Not set up" opens the template file's instructions for staff |
| Probe | member | Yes or No, with what it is used for |
| Air-cut test | generated file | "A 50 mm square, a 50 mm circle and a 10 mm Z move. The spindle stays off and the bit stays 10 mm above zero." with Save test file |
| What happened? | member | For each axis: Moved the right way, or Moved the wrong way; the measured width and depth; The circle was round |
| Result | checks | Ready with a check mark, or Not ready with the list of what is missing |
| Save to space library | - | Shares the profile with every member |

</div>

**Entry and exit.**

- entry: New machine, or Finish setup on an incomplete profile, which opens at the first missing value
- Closing the wizard keeps what was entered as a Not ready profile

### DLG-CAM-05 Relief { #dlg-cam-05 }

**Kind:** Panel · **Use cases:** [UC-CAM-02](#uc-cam-02) · **Status:** draft

**Purpose.** A few choices turn a picture into a body that can be cut.

**Mockup.** _To draw._

**States.**

- state empty: no source yet → "Choose a grayscale picture, or use a model"
- state coarse: an 8-bit image gives visible steps → "This picture has 256 levels, so steps of 0.04 mm may show. Smoothing hides them."
- state too deep: depth plus base is more than the stock → red field "Leaves nothing below the carving"
- state unreadable: the file cannot be read → "HackCAD can read PNG, JPEG and TIFF pictures"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Source | file or model | Choose image (PNG, JPEG or TIFF) or From a model, with the view direction |
| Width and height | image shape | Linked, so that the picture keeps its shape |
| Maximum depth and base | member | Depth of the deepest point, and the thickness left below it |
| High is | member | White or Black |
| Smoothing and edge fade | member | Sliders with values in mm |
| Preview | height field | The relief on the stock, updated while values change |
| Create relief | - | Adds the body and the two operations |

</div>

**Entry and exit.**

- entry: Relief in the CAM toolbar, with a stock face selected or not
- A colour picture is turned to grey, and the panel says so

### DLG-CAM-06 Height map { #dlg-cam-06 }

**Kind:** Dialog · **Use cases:** [UC-CAM-03](#uc-cam-03) · **Status:** draft

**Purpose.** Measures the copper before a shallow cut, with or without a probe.

**Mockup.** _To draw._

**States.**

- state incomplete: points are missing → "11 of 15 points" and posting stays blocked while the height map is on
- state suspicious: a point is more than 1.5 mm from zero → "Point 7 is 2.4 mm low. Measure it again."

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Grid | board size | Columns and rows, 5 × 3 by default, drawn on the board with numbers |
| Method | machine profile | "Probe" if the machine has one; otherwise "Touch off by hand" |
| Probe steps | generated file | Save probe file, run it, then Load results |
| Manual steps | guide | "Move to point 4. Lower the bit until it just touches the copper. Type the Z you read." with Next point |
| Map | measured values | Coloured map with the numbers shown, and the highest and lowest point |

</div>

**Entry and exit.**

- entry: Height map in SCR-CAM-05
- Turn off height map removes the block, and the isolation is cut flat

### SCR-CAM-01 CAM workspace { #scr-cam-01 }

**Kind:** Workspace · **Use cases:** [UC-CAM-01](#uc-cam-01), [UC-CAM-02](#uc-cam-02) · **Status:** draft

**Purpose.** The place where a job is built. The setup list on the left is the story of the job from first cut to last.

**Mockup.** _To draw._

**States.**

- state empty: no job → "No job yet. A job tells HackCAD which machine and blank you are using." with a Job setup button
- state ready: job and toolpaths exist → setups listed and toolpaths drawn
- state calculating: toolpaths are being made → spinner on the affected rows; the rest stays usable
- state out of date: the model or job changed after simulation → an amber line "Changed since the last simulation" with Simulate
- state problem: an operation cannot be made → red triangle, a one-line reason and a button that opens the operation

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| CAM toolbar | fixed | Job setup, Add setup, Face, Pocket, Contour, Drill, Bore, Engrave, V-carve, Relief, Simulate, Post G-code, Setup sheet; tools that need a job are unavailable until one exists, with the reason on hover |
| Job line | job | Machine name, blank size and a fit mark, such as "Shapeoko 3 XL · 21 × 15 in · fits" |
| Setup list | job's setups and operations | Setup A, Setup B; operations in running order with number, name, bit and state; drag to reorder where the order is safe |
| Operation state mark | simulation and toolpath state | Ready (check mark), Calculating (spinner), Needs a bit (amber circle), Problem (red triangle), Out of date (clock) |
| Zero marker | job zero | Three-colour axes with the word Zero at the chosen point on the stock; drag it to another corner, edge middle or centre |
| Stock outline | job stock | Translucent blank around the part, with its size on hover |
| Toolpaths | operations | Blue lines for cuts and dotted lines for moves above the stock; only the selected operation is drawn at full strength |
| Export side | setup | In a setup's right-click menu: Export side as DXF or SVG, with a layer per depth |

</div>

**Entry and exit.**

- entry: the CAM tab (Ctrl/Cmd+4); a face selected in Model is already selected for a new operation
- Clicking an operation opens SCR-CAM-02; Job setup opens DLG-CAM-01; Add setup opens DLG-CAM-02
- Simulate opens SCR-CAM-03; Post G-code opens DLG-CAM-03
- Moving an operation that must come first (pin holes) or last (the outline) is refused with the reason in the hint bar

### SCR-CAM-02 Operation panel { #scr-cam-02 }

**Kind:** Panel · **Use cases:** [UC-CAM-01](#uc-cam-01), [UC-CAM-02](#uc-cam-02), [UC-CAM-06](#uc-cam-06) · **Status:** draft

**Purpose.** One operation at a time, with the recommended bit, its reason and its numbers together.

**Mockup.** _To draw._

**States.**

- state ready: a bit is chosen and the path is made → path drawn and time for this operation shown
- state needs a bit: nothing suitable → E6 replaces E3
- state problem: no safe path → red reason, such as "The slot is 5 mm wide and this bit is 6.35 mm"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Name and explanation | operation type | Such as "Bore: widens a hole to an exact size by circling inside it" |
| Shape, side and depth | model feature | Read from the model, shown in purple if from a parameter; a typed value replaces it for this operation and shows Reset to model |
| Recommended bit | tool library | Picture, shop name and drawer, such as "1/4 in flat upcut · drawer B3", with Use this tool and Choose another |
| Why line | recommendation | One line, such as "Fits the 3/4 in slot, and clears chips upwards" |
| Feeds | presets | Gentle, Normal and Fast, with spindle speed, feed, plunge and chip load always shown and editable; a capped value says "Limited by the machine" |
| Missing bit card | recommendation | "No 82° countersink in the space library. A 90° V-bit leaves the screw head about 0.01 in proud." with Use 90° V-bit (marked Safe choice) and Add bit |
| Tabs | contour only | On, number, width and height; tabs can be dragged along the outline |
| Cannot reach | geometry and bit | Amber line and marks in the viewport where the bit does not fit, with Use a smaller bit |

</div>

**Entry and exit.**

- entry: click an operation, or add one from the toolbar with geometry selected
- Enter applies; Escape restores the values from before the panel was opened
- After a substitution, "Tool numbers skip from T4 to T6" offers Renumber tools

### SCR-CAM-03 Simulation { #scr-cam-03 }

**Kind:** Panel · **Use cases:** [UC-CAM-01](#uc-cam-01), [UC-CAM-02](#uc-cam-02), [UC-CAM-03](#uc-cam-03), [UC-CAM-05](#uc-cam-05), [UC-CAM-06](#uc-cam-06) · **Status:** draft

**Purpose.** The preview for CAM. A member should be able to see the cut, the time and the problems on one screen.

**Mockup.** _To draw._

**States.**

- state not run: no simulation for the current job → the stock uncut, with Simulate
- state running: checks are being made → progress and Cancel; the result line stays empty until it is complete
- state clean: no findings → E5 with a check mark and Post G-code available
- state findings: one or more → E4 sorted by time, and posting blocked
- state out of date: the job changed → the old picture is greyed with "Changed since this simulation"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Play, Pause, Step | simulation | Steps move by one tool move; speed 1×, 10×, 50× or Fit to 30 s |
| Scrubber | simulation time | One line for the whole job, divided by operation and setup; findings are marked on it |
| Run time | estimate | Per setup and in total, such as "31 min + 18 min" |
| Findings list | simulation | Kind, operation, setup and size, such as "Gouge · 2 Pocket · Setup A · 1.0 mm too deep" |
| Result line | simulation | "0 warnings. Ready to post." with a check mark, or "3 problems. Posting is blocked." with a red triangle |
| Finished size | simulation and model | For fitted holes and finished faces, the size reached beside the size asked for |

</div>

**Entry and exit.**

- entry: Simulate in the toolbar
- Clicking a finding moves the scrubber to its move, turns the view to it, draws the place in red with hatching, and selects the operation
- A cancelled simulation counts as not run

### SCR-CAM-04 Setup sheet { #scr-cam-04 }

**Kind:** Printed page · **Use cases:** [UC-CAM-05](#uc-cam-05) · **Status:** draft

**Purpose.** Carries the whole procedure to the machine on one page.

**Mockup.** _To draw._

**States.**

- state too long: the job does not fit one page → steps stay on page 1 and the bit list continues on page 2, with "1 of 2"
- state blocked: the job cannot be posted → the sheet can be previewed with "NOT READY TO RUN" across it, and not printed

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Title | job | Project, machine, date, member, file names, and "DRY RUN" in large letters when the files are dry-run files |
| Zero picture | job | The blank from above with the zero marked, its edges named, and the clear space needed from zero in X, Y and Z |
| Steps | job | Numbered: fix the blank, fit the first bit, touch off, run file A, flip, run file B |
| Flip step | setup | Picture and words: "Turn the blank over so that the front edge goes to the back. Put it on the two pins." |
| Bits | job tools | Number, shop name, drawer, spindle speed and how much must stick out of the collet |
| Safety check | fixed text and profile | Eye and ear protection, clamps clear of the path, emergency stop within reach, someone else present for a first run, and spindle switched off by hand where the machine needs it |
| Print | - | Letter or A4, one page |

</div>

**Entry and exit.**

- entry: Setup sheet in the toolbar, or after saving in DLG-CAM-03

### SCR-CAM-05 Board milling { #scr-cam-05 }

**Kind:** Panel · **Use cases:** [UC-CAM-03](#uc-cam-03) · **Status:** draft

**Purpose.** The whole board sequence, made in one action and still open to change.

**Mockup.** _To draw._

**States.**

- state no board: opened from CAM with nothing selected → "Choose a board, or import copper layers"
- state linked: the board changed → operations refresh, and the simulation is marked out of date
- state link broken: the board was deleted → the operations stay for viewing and cannot be posted, with Choose another board

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Source | board or files | Board name with a link mark, or the imported copper, hole and outline layers |
| Sequence | job | Isolation top, flip with pins, isolation bottom, drill passes by size, outline with tabs; sides appear only when they exist |
| Isolation | V-bit | Bit, depth, passes and overlap, with the resulting width, such as "3 passes · clears 0.31 mm" |
| Narrow gaps | board and bit | "2 gaps are narrower than the bit's 0.15 mm cut", marked on the board, with Use a finer bit and Go to the board |
| Touching nets | board | "SDA touches 5V", with Go to the board |
| Height map | machine profile | Off or On, with the points measured so far |

</div>

**Entry and exit.**

- entry: Mill this board on a board, or Import copper layers in the CAM toolbar

### SCR-CAM-06 Tool library { #scr-cam-06 }

**Kind:** Panel · **Use cases:** [UC-CAM-01](#uc-cam-01) · **Status:** draft

**Purpose.** Lists what is in the drawers, so that a member can match the screen to the bit in their hand.

**Mockup.** _To draw._

**States.**

- state empty: no space library is connected → the built-in bits are shown with "Connect the space library to see what is in the drawers"
- state invalid: an edited value is impossible → the field says why, such as "The cutting length cannot be longer than the reach"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Space bits | space tool library | Picture, shop name, drawer, type, diameter and flutes; filter by type and size |
| All bits | built-in library | The same list for bits that the space does not own, marked "Not in the space" |
| Bit editor | tool | Type, diameter, angle or corner radius, cutting length, reach, shank, flutes, chip load per material, shop name, drawer |
| Job tools | job | The numbers T1, T2 and so on used by this job, with Renumber tools |

</div>

**Entry and exit.**

- entry: Choose another in SCR-CAM-02, or Settings ▸ Tool library
- Add bit opens the editor with the size and angle that the operation needs already filled in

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
