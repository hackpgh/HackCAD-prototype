**Requirement.** When a region is picked for an extrude and the same sketch has others of exactly the same shape (also turned or mirrored, within 0.001 mm), a small card asks "Select the matching one too?", or names the number if there are more. Yes adds them all, No or simply going on leaves them out. The question comes once per pick. The added regions are remembered one by one, so they stay part of the step even if one is changed later.

**Rationale.** In the router table, both T-track slots need the same cut, and members forgot the second one (SRC-15#p25, SRC-20#p9).

**Verification.** A sketch with equal, mirrored and nearly equal regions.
