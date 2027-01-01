**Requirement.** A wizard asks for what HackCAD must know about a machine and explains how to measure it. Nothing is filled in with a guess. An incomplete machine opens at its first missing value.

- The app window must ask in this order for a starting template or a machine to copy, travel in X, Y and Z, units and maximum feeds, the spindle's range and who starts the spindle, the way bits are changed and Z is measured again, and probe support.
- The app window must show empty fields for values that are not known, must not suggest a travel, and must not copy travel, the directions and scales of the axes, or an air-cut confirmation from another machine. It must say that the commands for a bit change are copied and that the air-cut test does not test them.
- The profile store must refuse a travel outside 10 to 5000 mm or a feed outside 1 to 50000 mm/min, and must show the value in the other unit to expose a mistake between inches and mm.
- The app window must open an incomplete profile at its first missing value, and must keep what was entered when the wizard is closed.
- The profile store must save a profile to the space library only when it is Ready, with the member's name and the date, and must let a profile that is Not ready be kept in the member's own library.
- The profile store must keep every earlier version when a shared profile is replaced, and must show who changed what. It must not replace one that differs from the one the member's profile was made from before the member has seen its version and agreed.

**Rationale.** The source copies a known machine as a base (SRC-16#p27). Travel is left out of the copy, because a wrong travel is worse than none. The accepted ranges are assumed.

**Verification.** Qt Test walks through the wizard; GoogleTest covers limits and saving. An incomplete profile becomes Ready only after its travel, feeds, spindle and bit-change commands are supplied and the air-cut test is confirmed.
