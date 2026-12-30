**Requirement.** A driven joint is the input of a mechanism. Its speed comes from the motor part, and it can be turned by hand.

- The motion engine must let a motor, or any revolute, slider or cylindrical joint, be driven at a constant speed: the typed one, else the one that the motor part states, else 60 rpm or 10 mm/s.
- The motion engine must refuse a speed that is not a finite number, and must treat a negative speed as the other direction.
- The motion engine must let the driven joint be moved to a typed value or with a handle, moving everything that is linked to it.
- The motion engine must refuse a second drive on joints that are already linked to a driven one, naming the first drive.
- The motion engine must report the joint value at which the mechanism cannot move further.
- The motion engine must run a driven joint until the member stops it or the mechanism cannot move further, and must keep a whole run as one step of Undo.
- The motion engine must place the parts of a run by the time that has passed alone, so that the same steps of time give the same positions.

**Rationale.** The motor joint "makes the crank the input, so you can run the mechanism instead of dragging it" (SRC-24#p16).

**Verification.** GoogleTest with the toaster's linkage. The toaster's motor joint runs at 60 rpm without a typed number.
