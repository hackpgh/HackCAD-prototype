**Requirement.** Every part shows whether it is held, partly held or free, and the totals are always in view. Dragging respects the state.

- The assembly solver must report each part as Placed with no free movement left, Free with all of them, and otherwise Partly placed with the list of directions that are free. The states are against the part that stays still. Of a group that hangs together but not on that part, one part is Free and takes the others along, and these are reported against it.
- The viewport must draw placed parts solid, partly placed parts with an arrow for each free direction, and free parts with a dashed outline and the tag "free".
- The app window must show the totals as "6 placed · 2 free", with "· 1 partly placed" when there are any, leave out a state that no part has, and update them after each change.
- The assembly solver must move a dragged part only in its free directions, and must not move a placed part.
- The core's interface must give the state and the free directions to other components, so that automatic layout can respect them.

**Rationale.** The states and their look are from SRC-28#p19. Colour must never be the only sign (SRC-16#p8).

The directions are counted at the place where a part stands. A part whose constraints prevent a movement only together, at just this place, is still reported as able to make it.

**Verification.** GoogleTest for states and dragging; Qt Test and a grayscale screenshot for the look. The three states can be told apart in a black-and-white screenshot.
