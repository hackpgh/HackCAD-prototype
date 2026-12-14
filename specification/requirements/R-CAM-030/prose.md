**Requirement.** A short file that cannot cut shows whether the machine moves the right way, the right distance, and in round circles. What the member saw corrects the profile. The test has to be passed again after every correction.

- The G-code post must write a test with a 50 mm square, a 50 mm circle and a 10 mm Z movement, with every point at least 10 mm above zero, no spindle start, no bit change, and a feed of at most 500 mm/min or the machine's maximum if that is lower.
- The G-code post must refuse to write the test while any travel, feed or unit is missing, or when the travel is too small for it (60 mm in X and Y, 25 mm in Z).
- The G-code post must be able to write the test for a profile whose only missing parts are the bit-change block and the air-cut confirmation, because the test uses neither.
- The profile store must reverse an axis that the member reports as moving the wrong way.
- The profile store must correct an axis's scale by intended size / measured size when the difference is 5% or less, and must refuse to correct a larger difference, sending the member back to the units.
- The profile store must record the air cut as confirmed only when every axis moved the right way, both sides measure 50 mm within 0.5 mm, and the circle was round, all in the same test and after the last correction.
- The profile store must require a new test after any change to travel, units, axis directions, scales or the start block.

**Rationale.** The test and its corrections come from UC-19 (SRC-15#p56, SRC-16#p27). Scaling away a large error would hide a mistake in the units, which is a factor of 25.4. The 5%, the 0.5 mm and the feed limit are assumed. The test may run before the bit-change commands are known, so that the travel and directions of a new machine can be proved early; it still cannot be posted to.

**Verification.** GoogleTest checks the text with the separate interpreter and applies corrections. The manual test runs on the Shapeoko, set up as if it were unknown. A machine with X reversed passes on the second test, and its circle still runs in the right direction.
