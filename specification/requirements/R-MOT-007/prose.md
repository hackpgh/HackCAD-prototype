**Requirement.** Instead of typing coordinates, the member drops the motor near the end of a rail and chooses the side on which the belt runs.

- The motion engine must offer the snap when a motor is put down within 20 px of the end of an extrusion or rail.
- The motion engine must offer Belt side Front and Back, and place the shaft upright beside the rail's end on that side.
- The motion engine must set the first offset so that the motor and its pulley are at least 2 mm clear of the rail and of any wheels on it, and must show both offsets as dimensions that can be dragged or typed.
- The motion engine must add the chosen pulley to the shaft, at a height where its belt is level with the idler if one exists.
- The motion engine must keep the motor at its offset from the rail's end when the rail's length changes.

**Rationale.** Members cannot know X -32 and Y 64 before the plate exists (UF-14, SRC-27#p26). The 2 mm and the 20 px are assumed. The offer comes when the motor is released and not while it is dragged. Back is the same side of the rail at both of its ends. Another offset later is set by snapping the motor again.

**Verification.** GoogleTest for positions; Qt Test for the drag. With Belt side Back, the slider's motor stands at X -32, Y 64 relative to the rail's end.
