**Requirement.** Three clicks, on the pulley, the idler and the carriage, give a belt of the right length, its clamp, its link and the numbers for the firmware.

- The motion engine must work out the loop length from the pulleys' pitch diameters (teeth x pitch / pi) and positions as straight parts plus arcs, within 0.1 mm, for two or more pulleys.
- The motion engine must, for an open belt, add 5% for clamping and round up to the next 50 mm for the length to buy.
- The motion engine must, for a closed loop, choose the nearest stock length from the library and say how far, and which way, to move the idler, and must refuse a closed loop that needs a longer move than the idler's slot, which the member states, allows.
- The motion engine must, for an open belt, add a belt clamp to the driven part, and the link from the motor to its slider, in the same undoable step.
- The motion engine must report pulleys that are not in one plane within 0.5 mm or not parallel within 0.5 degrees, with the offset.
- The motion engine must report parts that the belt passes through, and must warn when fewer than 6 teeth of the motor pulley, or of a pulley that turns a shaft, are in contact.
- The motion engine must work out everything again when the pulleys move or their teeth change.
- The assembly solver must list the belt on the BOM with the length to buy.

**Rationale.** Two sources describe belts: a closed loop from stock lengths (SRC-16#p17) and an open belt clamped to the carriage (SRC-27#p13); both are kept. With 20-tooth pulleys, the 1,370 mm loop corresponds to 665 mm between centres. The 5% and the rounding to 50 mm are **assumed**: they reproduce the tutorial's 1,450 mm. The other limits are assumed too. The stock lengths are those that shops listed on 2026-12-30; a loop of 240 mm was not among them, so TC-3 brings its own list. The panel asks for one idler; the core takes several. The two screws of the clamp are left to the member. How tight a belt has to be is not worked out.

**Verification.** GoogleTest compares with the exact formula. The camera slider gives 40 mm per turn, a 1,370 mm loop, 1,450 mm to buy and 80 steps per mm.
