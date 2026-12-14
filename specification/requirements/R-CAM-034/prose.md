**Requirement.** Members see what a bit cannot carve before the machine starts. Long calculations do not hold up the rest of the app.

- The toolpath engine must recommend the largest finishing bit that keeps at least 95% of the relief's area within 0.1 mm, from the bits that the space owns.
- The toolpath engine must mark the places where the chosen bit leaves more than 0.1 mm, and must offer the next smaller bit that is owned.
- The toolpath engine must calculate a relief of 300 x 300 mm at 0.1 mm in under 60 s on the minimum hardware.
- The toolpath engine must calculate in the background with its progress, must stop within 1 s when cancelled, and must keep a cancelled operation as "not calculated" without a partial path.

**Rationale.** SRC-16#p25 asks for the check against the finest detail, and SRC-15#p56 for the 60 s and cancelling. The limits of 95% and 0.1 mm are assumed.

**Verification.** GoogleTest with generated grooves; a performance test in CI. Fine engraving in a relief is marked as lost with a 6 mm ball nose, and not with a 1 mm one.
