**Requirement.** A slider spreads the parts along the directions in which they are joined. It is a view only: no part or joint changes.

- The assembly solver must move each part along its joint's axis or face direction, in the reverse order of joining, so that at 100% no two parts' boxes overlap.
- The assembly solver must list the build order as numbered steps that follow the slider, and must let the member reorder them.
- The assembly solver must not change any position, joint or study, and must return every part exactly to its place at 0%.
- The app window must let Space switch between assembled and exploded while the Explode panel is open, and only then.
- The assembly solver must keep a sub-assembly together as one step unless it is opened.

**Rationale.** The view shows the order in which the real parts go together (SRC-19#p22). Two sources use Space differently (SRC-18#p28 for Explode, SRC-16#p34 for repeating the last tool); it toggles Explode only while that panel is open.

**Verification.** GoogleTest checks positions; Qt Test checks the key. The handheld can be read from the exploded view as a sequence of steps.
