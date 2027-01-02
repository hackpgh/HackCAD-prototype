**Requirement.** Two ready-made studies replace keyframes: one runs every joint to its limits, the other presses every button.

- The motion engine must run each free joint with limits from its lowest to its highest limit and back, one after another with the others at rest, and then all together.
- The motion engine must run a revolute joint without limits through one full turn, and must leave out a slider without limits and say so.
- The motion engine must run joints tied by a link once, through their driver.
- The motion engine must bring every joint back to where it was when the study ends or is stopped.
- The motion engine must check each button cap that lies over a switch by moving it by the switch's travel, and report "reaches the switch", "does not reach" with the missing distance, or "binds" with the part that it hits.
- The motion engine must say "not checked" of a switch whose travel nobody stated, that is a shape without a button, or that has no cap within 10 mm over its button.

**Rationale.** Keyframes are unfamiliar to most members (UF-19). Interference at rest does not show a button that binds when it is pressed (UF-65). Caps move along the switch's own axis; its travel comes from the library part. The 10 mm are our own.

**Verification.** GoogleTest with the slider and a case with three buttons. The slide runs from 0 to 500 and the pan from -45° to 45°, and then both together.
