**Requirement.** The cut list is worked out from the parts each time, so it is never out of date. Parts are grouped by stock; equal ones share a row with a quantity, such as "Leg × 4". Each row has the part, quantity, thickness, width, length (along the grain), grain and notes, with the largest parts first. "Rough sizes" adds 1/4 in of thickness and 1 in of length for milling, for rough boards only. A part that has no stock yet is listed apart with "Pick a stock". Clicking a row selects its parts in the model, and the reverse. The list can be saved as CSV, with sizes as fractions and as decimals.

**Rationale.** The extra for milling is from SRC-26#p17; it does not apply to plywood or ready boards, which is an assumption. SRC-15#p47 says the cut list is never stored.

**Verification.** GoogleTest on the tutorials' parts; Qt Test for selection.
