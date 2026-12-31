---
id: SCR-MOTION-02
title: Links and drive
status: active
version: pending
rev: 4
maturity: draft
area: MOTION
kind: Panel
serves: [F-MOT-1]
satisfies: [F-MOT-1.AC2, F-MOT-1.AC5, F-MOT-1.AC6]
hash: 43889b516212
pins: [definition@0.12.4]
refs: [DLG-MOTION-01, DLG-MOTION-02]
---

E1: Links menu | while a joint turns or slides | "Gear pair", "Belt drive", which opens DLG-MOTION-02, "Belt between two joints", "Lead screw", "Rack and pinion", and "Motor", which drives a joint without a link
E2: Link details | link | "Driver" and "Driven" as lists of the joints that fit, the sizes that the kind needs, such as "Belt pitch" and "Driver teeth", "Ratio", and "Reverse direction"
E3: For the firmware | link | "80.00 steps per mm" or per degree, with "Steps per turn" of the motor and "Microstepping"
E4: Drive | link or joint | "Add a motor" or "Delete motor"; the speed of a motor, such as 60 rpm, "from the part" or typed, with "Run"; and a Turn handle to move the joint by hand
E5: Drive together | driver of a link | Ties more joints, such as the second screw of a gantry, to one motion
E6: Check mesh | gear link | "Check mesh" looks at one full turn and says "No tooth collisions in a full turn." or where teeth run into each other or lose contact; a change of the gears marks the result as out of date; "Change the gears" opens DLG-MOTION-01
E7: Drive this gear | gear's right-click menu, or "Drive a gear" at the link | The motors of the library that turn, "Room to move" for the length of the slots, ± 1.5 mm by default, and "On the side of the gear"; one click adds the motor, its holes, the bore of the gear and the drive
E8: Rail-end snap | motor put down near the end of a rail, or "Set beside a rail end…" in its menu in the tree | "Belt side" with "Front" or "Back", "From the rail end" and "From the rail centre", which can be typed or dragged in the view, and "Add pulley GT2 20T"
E9: Belt | link with a real belt | "The belt is 1370 mm long. Buy 1450 mm." with what is wrong with it now, and "Change the belt", which opens DLG-MOTION-02
S1: state linked: → details as above
S2: state incomplete: a linked joint was deleted → red triangle with "Repair" or "Delete link", and nothing to drive
S3: state loop: the new link would fight another → "This joint is already driven by Belt drive." and it is not added
S4: state running: a motor runs → "Stop" in place of "Run", the parts move in the view, and Esc or a limit ends it where it stands, as one step of undo
S5: state stopped: the parts cannot move further → the handle stops there and a line names the joint and its limit
I1: entry: click a link in the Joints list, Drive joint in the menu of a joint there, or the Links menu
I2: A new link is added by OK, and the panel stays open to try it; a change of a link that is there counts at once, each as one step of undo
I3: The Turn handle goes round as often as wanted; on a joint that slides one turn moves the part 10 mm (1/2 in)
A1: The Turn handle has a number field beside it, and the arrow keys turn it
