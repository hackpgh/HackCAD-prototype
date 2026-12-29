**Requirement.** When the right bit is not in the drawers, HackCAD offers the nearest usable one and says what it will do to the part. It never swaps a bit without asking.

- The toolpath engine must mark an operation "needs a bit" when no suitable bit is owned, and must keep that state until the member accepts a substitute or adds a bit.
- The toolpath engine must offer as substitutes only tools that can make the cut without removing material outside the shape allowed by the hole or pocket, and must mark the one with the smallest effect as the safe choice.
- The toolpath engine must state the effect of each substitute in one sentence with a number, taken from the substitution table for countersinks: a 90 degree bit for an 82 degree #10 flat head leaves the head about 0.01 in proud when the diameter of the screw hole is given, and 0.03 in is said when it is not.
- The toolpath engine must not change a tool without the member's action.
- The toolpath engine must renumber the job's tools on request, in the order of first use from T1 without gaps, and must update every operation, the setup sheet and the files that are posted afterwards.
- The toolpath engine must mark the simulation out of date after a substitution, and the posted files out of date after renumbering.

**Rationale.** Members cannot judge a substitution by themselves (UF-33), and tool numbers that jump from T4 to T6 invite fitting the wrong bit (UF-37, SRC-20#p28). Silent swaps would hide the effect on the part.

**Verification.** GoogleTest covers the rules and the renumbering; Qt Test covers the card. The countersink operation warns, the 90 degree V-bit clears the warning, and renumbering closes the gap.
