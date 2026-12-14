**Requirement.** Every pair of bodies is compared. Overlaps are listed with their size, overlaps that a press fit intends are listed apart, and the tightest gap is given.

- The assembly solver must report each pair of bodies whose shared volume is more than 0.001 mm3, with both names and the volume, and must not report parts that only touch.
- The assembly solver must list an overlap that comes from a fit stored on a feature apart as intended, as long as it is no deeper than that fit.
- The assembly solver must report the smallest distance between bodies that do not touch, with both names.
- The assembly solver must include reference bodies, such as travel envelopes, unless the member turns them off.
- The assembly solver must be able to check the positions as shown, with all sliding joints at their highest limit, and with all at their lowest.
- The assembly solver must mark the result out of date when a part, a joint value or a fit changes, and must report a body that could not be checked instead of leaving it out.
- The assembly solver must check the handheld's nine bodies in under 2 s, and 500 parts in under 30 s in the background, on the minimum hardware.

**Rationale.** Fits by design are listed apart (SRC-18#p28). Open drawers and the mill's envelope are checked in SRC-23#p16. A silent omission would look like a pass. The volume limit and the times are assumed.

**Verification.** GoogleTest with exact solids; the tutorials' values as acceptance tests. The handheld gives 9 bodies, 0 overlaps and a tightest gap of 0.2 mm.
