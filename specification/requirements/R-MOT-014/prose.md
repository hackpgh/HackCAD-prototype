**Requirement.** Three more ways to turn one movement into another, made in the same way as a gear pair: bodies, joints and link together.

- The motion engine must make a plate cam from its base radius, lift, and rise, dwell and fall angles, with a smooth rise and fall (cycloidal), and a follower on a slider.
- The motion engine must refuse a cam whose angles do not add up to 360 degrees, or whose shape would undercut its follower's roller, naming the place.
- The motion engine must make a bevel pair at 90 degrees from a ratio and a tooth size, with the tips of both cones meeting.
- The motion engine must make a worm pair from the ratio and the worm's starts, with the ratio equal to wheel teeth / starts.
- The motion engine must mark a worm pair as one that the wheel cannot drive when the worm's lead angle is below 5 degrees, and must not let the wheel of such a pair be dragged.
- The motion engine must create the joints and the link of each generator in the same undoable step, and apply the mesh check to bevel and worm pairs.

**Rationale.** MX-6 names cams, bevel and worm gears among the mechanisms (SRC-15#p21). The sources give no details; the cycloidal curve, the 90 degree axes and the 5 degrees are **assumed**.

**Verification.** GoogleTest measures movement over one turn. Each pair turns at its ratio, and the follower rises by exactly the lift.
