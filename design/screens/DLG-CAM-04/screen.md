---
id: DLG-CAM-04
title: Machine setup
status: active
version: pending
rev: 10
maturity: draft
area: CAM
kind: Wizard
serves: [F-CAM-6]
satisfies: [F-CAM-6.AC1, F-CAM-6.AC2, F-CAM-6.AC3, F-CAM-6.AC4]
hash: 695350f95531
pins: [definition@0.12.4]
---

E1: Start from | profiles | For a new machine only, until it is kept: Generic G-code machine, or Copy of one of the machines in the list, with a line that says what is not copied
E2: Travel X, Y, Z | member | Three lengths, empty until typed, with the jog guide: "Move to one end, set the position to zero, move to the other end and type what you read."
E3: Units and feeds | member | Millimetres or Inches, then the highest feed for X and Y and for Z, with the other unit beside each value
E4: Spindle | member | Lowest and highest speed, and "Who starts the spindle?": The G-code, or I switch it by hand
E5: Bit changes | member | During the job, or One file per bit; during the job, how Z is measured again: Bitsetter, Probe, or I touch off by hand; with a Bitsetter, who starts it
E6: Bit-change commands | profile's template | Read-only summary; "Not set up" has the button "How staff set them up", which says where the machine's file is and what to write
E7: Probe | member | Yes or No, with what it is used for
E8: Air-cut test | generated file | "A 50 mm square, a 50 mm circle and a 20 mm Z move. The spindle stays off, and the shapes are drawn 10 mm above zero.", where to set zero and which free room to measure there with a ruler from the tip of the pen that draws the square, when the paper comes under it, all moves and stops of the file in their order and when to stop it, taking the hands away before resuming, Save test file, then the name, with the number of the test, and the folder of the file with Open folder; "Older test files in this folder: ‹names›. Do not run them. HackCAD does not delete them." when there are some; above it, when the test of another member failed, what was wrong, who reported it and when, and that the own version is not ready until a new test confirms it
E9: What happened? | member | Once a test file is saved, also on a ready machine: Number of the test that you ran, with "It is in the first line of the file on the controller."; "It went much too far, so I stopped it"; for each axis Moved the right way, or Moved the wrong way, by where the bit goes over the work, with a sentence for a machine whose table moves; the measured width and depth, and Z between stop 2 and stop 3, all unnecessary when the test was stopped; that the square is measured after the end of the file; The circle was round, Yes or No; Check the result; then what follows from it, for a shared machine that failed for whom it is stopped and who still has to be told, or why nobody is warned, and, when a bad result could not be saved, that the machine counts as not ready only until HackCAD is closed
E10: Result | checks | "Ready" with a check mark, or Not ready with the list of what is missing and its step; below it who changed what and when
E11: Save to space library | - | Shares a ready profile with every member; Replace version N when the space has another version than the one that this machine is made from, after showing who and what
E12: Name | member | What members see in the machine list, such as "Shapeoko, back bench"; on the first step, filled with the name of the machine copied
E13: Circuit boards | member | "Does it mill the circuit boards here? Mill this board then takes it without asking." Yes or No, on the step with the bit changes; no machine has Yes before a member says so, and a copy of a machine starts without it. It is shared with the machine, and it does not undo the air-cut test. Below it "Hole for a jumper wire" and "Ring around it", the drill and the pad of new jumpers; empty they are 0.9 mm and 2 mm
S1: state incomplete: a required value is empty → Next unavailable; the first empty field is marked with what to measure
S2: state correction: an axis or scale was corrected → "X has been flipped. Run the test again before using this machine."
S3: state units: the measured size is off by more than 5% → "The square is 1.97 mm instead of 50 mm. The units are probably wrong.", with the steps per millimeter in the controller as the usual cause; also when the test was stopped because the machine went much too far
S4: state not ready: saved without bit-change commands → "You can plan and simulate with this machine, but not post"
S5: state published value: a value comes from the maker's data → "Published value, not measured on this machine" with its source under the field, until the member types one
I1: entry from Job setup: New machine in the machine list, Finish setup on an incomplete profile, which opens at the first missing value, or Change setup on a ready one
I2: Closing the wizard keeps what was entered as a Not ready profile; a new machine in which nothing was entered leaves nothing behind
A1: Each step opens at its top, with its heading in sight, wherever the step before was scrolled to; it has a heading that is read out with "step 3 of 6"
