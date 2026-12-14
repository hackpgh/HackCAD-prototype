**Requirement.** One action copies a working side to the other side, with its bodies, joints, links and drive, and ties both to the same motor.

- The motion engine must mirror every body, joint, limit, link and drive of the selected mechanism about the chosen plane, in one undoable step.
- The motion engine must keep the copy linked, so that a change to the first side changes the second.
- The motion engine must, with Shared input on, which is the default, join the copied crank to the same driven shaft and make no second motor.
- The motion engine must turn Shared input off with a reason when the shaft does not reach the mirrored crank, and then make a drive of its own that runs in step.
- The motion engine must turn the direction of movement so that both sides move as mirror images.
- The motion engine must warn when a selected mechanism has a joint to a part that is not selected and not on the mirror plane, naming the joint.

**Rationale.** Mirroring parts and joints by hand is easy to get half right (UF-74). The N20 motor has a shaft on both sides (SRC-24#p17).

**Verification.** GoogleTest compares both sides over one turn. Both wings go up together on one motor.
