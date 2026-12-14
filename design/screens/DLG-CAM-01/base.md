---
id: DLG-CAM-01
title: Job setup
status: active
version: 0.1.0
rev: 0
maturity: draft
area: CAM
kind: Panel
serves: [F-CAM-1, F-CAM-4 (E6 E7)]
satisfies: [F-CAM-1.AC1, F-CAM-1.AC2, F-CAM-1.AC3, F-CAM-4.AC4]
hash: e9dfda184d90
pins: [definition@0.2.0]
---

E1: Machine | profiles, space library first | Drop-down with "Ready" or "Not ready: travel missing" beside each name; New machine at the end
E2: Stock | model, stock library | Part + margin (with the margin field, 1/2 in for wood projects), From the stock library, or Body (such as As-cast body)
E3: Size line | stock and machine travel | Blank size and travel, with a check mark if it fits or a red triangle and both sizes if not
E4: Zero | stock | Top or bottom and nine positions; the default is the top, front-left corner
E5: Explanations | help text | On hover or focus. Zero: "The point on your blank where you touch off the bit. The machine measures everything from here." Stock margin: "Extra material around the part. It holds the tabs and the pins."
E6: Workholding | model | Spoilboard and clamps, Vise with soft jaws, or Tape; then "Click the face that sits in the jaws"
E7: Grip check | contact result | Green check "The jaws have enough contact", or an amber reason with I have checked the grip
E8: Create job | - | Creates the job and setup A; unavailable while the blank does not fit
S1: state no machine: no profile in the library → "Add your machine first" with New machine
S2: state does not fit: the blank is larger than the travel → "The blank is 40 × 15 in. The Shapeoko 3 XL can move 33 × 17 in."
S3: state machine not ready: an incomplete profile is chosen → "You can plan and simulate on this machine, but not post: travel Z is missing." with Finish setup
S4: state nothing to machine: the model has no machining feature → the job is made with an empty setup and "Add an operation from the toolbar"
I1: entry: Job setup in the toolbar; Escape cancels without creating a job
I2: Clicking a corner of the stock in the viewport sets the same value as the Zero field
A1: The explanations appear on keyboard focus as well as hover, and are read out after the field's name
<!-- file: prose.md -->
Four choices describe the job. A machine that is not ready can still be used for planning, so a member can learn before the machine is measured.
