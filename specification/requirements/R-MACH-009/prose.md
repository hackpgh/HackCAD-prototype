**Requirement.** Mirroring a cast part makes a different part, which needs a second pattern. HackCAD says so before it makes the copy and offers to turn a copy round instead. If the member keeps the mirror, the copy is marked "needs its own pattern". A part that is its own mirror image gives no warning, nor does a copy that is only moved or turned. Drawings of castings have their own template: the title block gives the alloy, such as A356-T6, and two general tolerances, machined ±0.1 mm and as-cast ±1 mm, which can be changed.

**Rationale.** One pattern makes both side plates only because the second is turned and not mirrored (SRC-22#p16, UF-44). The tolerances are from SRC-22#p19 (UF-46).

**Verification.** GoogleTest for the rule, Qt Test for the message.
