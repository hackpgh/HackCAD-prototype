**Requirement.** Each operation gets one recommended bit and one sentence that says why. The choice follows fixed rules, so the same job always gets the same answer.

- The toolpath engine must only recommend a tool whose type suits the operation, whose diameter is no larger than the narrowest place it must enter, and whose reach is at least the depth of the cut.
- The toolpath engine must prefer tools owned by the space, and among those that qualify must take the largest diameter, then the tool already used in the job, then the lowest drawer name.
- The toolpath engine must recommend an upcut tool for a pocket and a compression or downcut tool for an outline in sheet goods, if one qualifies.
- The toolpath engine must recommend a 60 degree V-bit for engraved lines up to 0.6 mm wide if the space owns one.
- The toolpath engine must give each recommendation a reason of one sentence that names the limit that decided it.
- The toolpath engine must report "no suitable bit", with the size and type needed, when nothing qualifies, and must not recommend an unsuitable tool instead.
- The toolpath engine must take what a cut asks of its bit (the narrowest place, an inside corner, a hole, a screw head with its angle, or a line width) from the operation, where a member types it until the shapes of the model give it.

**Rationale.** The rules come from the picker described in SRC-15#p54 and the two recommendations in SRC-20#p19 and SRC-20#p20. Largest-first is the usual choice for stiffness and speed. The 0.6 mm limit is assumed.

**Verification.** GoogleTest with a fixed set of the space's bits, including bits that are one step too wide or too short. The T-track pocket gets the 1/4 in flat upcut from drawer B3, and the fence scale gets the 60 degree V-bit.
