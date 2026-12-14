**Requirement.** There are two ways to label the same dimensions. Guided, for new members, uses highlighted pills with the name and the number ("r_corner = R12"), puts the group letter at the arc's centre, and marks the other equal corners "= A". Standard is plain drafting text: "R12", or "2X R30" for two equal features; names appear on hover. Lines, arrows and positions are the same in both, so switching moves nothing.

The Dimensions switch is at the bottom left of the viewport. The choice belongs to the member, not to the project. It starts as Guided when guided mode is on and as Standard when it is off. Hovering an = A tag, or the dimension itself, lights up the whole group. Drawings and exports always use Standard.

**Rationale.** Beginners need to see where a number comes from; experienced members find the same information in the way. Because only the labels differ, two people can look at one sketch and mean the same thing.

**Verification.** The same sketch is read in both styles, and its exported label set is compared with the Standard one.

- TC-1 (Qt Test): One corner group in two styles.
- TC-2 (Qt Test): Nothing moves.
- TC-3 (Qt Test): Per member.
- TC-4 (Qt Test): Hover.
- TC-5 (GoogleTest): Exports are Standard.
