---
id: DLG-CAM-01
title: Job setup
status: active
version: pending
rev: 4
maturity: draft
area: CAM
kind: Panel
serves: [F-CAM-1, F-CAM-4 (E6 E7)]
satisfies: [F-CAM-1.AC1, F-CAM-1.AC2, F-CAM-1.AC3, F-CAM-4.AC4]
hash: 80c10e299b23
pins: [definition@0.12.4]
refs: [DLG-CAM-04, SCR-CAM-01]
---

E1: Machine | profiles, space library first | Drop-down with "Ready" or "Not ready: travel missing" beside each name, and "Missing" beside a machine that a job names and no library holds; New machine at the end opens the machine setup (DLG-CAM-04); below it Finish setup for a machine that is not ready, or Change setup
E2: Stock | model, stock library | Part + margin (with the margin field, 1/2 in for wood projects), From the stock library, or Body (such as As-cast body)
E3: Size line | stock and machine travel | Size and thickness of the blank with a check mark if it fits, and the travel below it, such as "Blank 21 × 15 in, 3/4 in thick ✓" and "Travel 32 × 16 in"; both in red if it does not fit; "Travel not known" and no check mark for a machine without travel
E4: Zero | stock | Top or bottom, nine positions, and Pick a point for any other place on the blank; the default is the top, front-left corner
E5: Explanations | help text | On hover or focus. Zero: "The point on your blank where you touch off the bit. The machine measures everything from here." Stock margin: "Extra material around the part. It holds the tabs and the pins."
E6: Workholding | model | Spoilboard and clamps, Vise with soft jaws, or Tape, for the setup that is chosen in the job; none is chosen at the start. With clamps "Add a clamp", a list of them and for the chosen one "From the left", "From the front", "Along X", "Along Y" and "Height"; with a vise "Click the face that sits in the jaws", then "✓ 1 face" and "Pick another face", with "Jaw width" and "Jaw height"
E7: Grip check | contact result | A green check with "The jaws have enough contact" and the share of their area, or an amber reason with "I have checked the grip". Tape, no clamp and no choice are never green, because HackCAD cannot check them
E8: Create job | - | Creates the job and setup A, or saves the change of one that exists (the button then reads Save); unavailable while the blank does not hold the part or does not fit, with the reason above it
E9: Name and part | model | The name of the job, which starts as that of the project, and Part to cut when the model has more than one body
S1: state no machine: cannot come up, because the Shapeoko 3 XL ships with HackCAD and is always in the list
S2: state does not fit: the blank is larger than the travel → "The blank is 40 × 15 in. The Shapeoko 3 XL can move 32 × 16 in."
S3: state machine not ready: an incomplete profile is chosen → "You can plan and simulate on this machine, but not post: travel Z is missing." with Finish setup
S4: state nothing to machine: the model has no machining feature → the job is made with an empty setup; the CAM tab then says how operations are added (SCR-CAM-01.S7)
S5: state nothing to cut: the model has no body → Create job is unavailable, with the reason above it
I1: entry: Job setup in the toolbar; Escape cancels without creating a job
I2: Clicking a corner, an edge middle or the centre of the stock in the viewport, or dragging the zero marker there, sets the same value as the Zero field; with Pick a point any place on the blank can be clicked
I3: A clamp or a jaw is drawn in the view where its numbers put it, and follows them
A1: The explanations appear on keyboard focus as well as hover, and are read out after the field's name
