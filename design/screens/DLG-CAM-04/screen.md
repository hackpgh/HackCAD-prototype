---
id: DLG-CAM-04
title: Machine setup
status: active
version: 0.4.0
rev: 1
maturity: draft
area: CAM
kind: Wizard
serves: [F-CAM-6]
satisfies: [F-CAM-6.AC1, F-CAM-6.AC2, F-CAM-6.AC3, F-CAM-6.AC4]
hash: 0615d2d9e04d
pins: [definition@0.3.0]
---

E1: Start from | profiles | Generic G-code machine, or Copy a machine
E2: Travel X, Y, Z | member | Three lengths with the jog guide: "Move to one end, set the position to zero, move to the other end and type what you read"
E3: Units and feeds | member | Millimetres or inches, then maximum feed for X and Y and for Z
E4: Spindle | member | Lowest and highest speed, and "Who starts the spindle?": The G-code, or I switch it by hand
E5: Bit changes | member | During the job, or One file per bit; then how Z is measured again: Bitsetter, or I touch off by hand
E6: Bit-change commands | profile's template | Read-only summary; "Not set up" opens the template file's instructions for staff
E7: Probe | member | Yes or No, with what it is used for
E8: Air-cut test | generated file | "A 50 mm square, a 50 mm circle and a 10 mm Z move. The spindle stays off and the bit stays 10 mm above zero." with Save test file
E9: What happened? | member | For each axis: Moved the right way, or Moved the wrong way; the measured width and depth; The circle was round
E10: Result | checks | Ready with a check mark, or Not ready with the list of what is missing
E11: Save to space library | - | Shares the profile with every member
E12: Name | member | What members see in the machine list, such as "Shapeoko, back bench"; on the first step, filled with the name of the machine copied
S1: state incomplete: a required value is empty → Next unavailable; the field is marked with what to measure
S2: state correction: an axis or scale was corrected → "X has been flipped. Run the test again before using this machine."
S3: state units: the measured size is off by more than 5% → "The square is 1.97 mm instead of 50 mm. The units are probably wrong."
S4: state not ready: saved without bit-change commands → "You can plan and simulate with this machine, but not post"
I1: entry: New machine, or Finish setup on an incomplete profile, which opens at the first missing value
I2: Closing the wizard keeps what was entered as a Not ready profile
A1: Each step has a heading that is read out with "step 3 of 6"
