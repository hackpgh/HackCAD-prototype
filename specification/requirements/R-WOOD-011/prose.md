**Requirement.** Test fit compares the parts as they stand. A space of more than 0.010 in where a joint should touch is a gap (a fit gap set on purpose does not count). Two bodies that share more than 0.001 in are an overlap. The list gives the two parts and the size, largest first, for example "Gap 1/16 in · Shelf 2 in Left side". Gaps are outlined in amber, overlaps in red and hatched; a click shows the place. It runs by itself after each joint, without holding up the window, and takes at most 2 seconds for 50 parts. Fix fit changes the length of the part that goes into the joint. If that length is set by a parameter, HackCAD names the parameter and leaves the choice to the member. When nothing is found, it says "All joints fit".

**Rationale.** SRC-16#p20 describes the automatic check and Fix fit. The limits are assumed: 0.010 in is about the thickness of two sheets of paper, and less than most saws can hold.

**Verification.** GoogleTest with seeded faults, Qt Test for the list.
