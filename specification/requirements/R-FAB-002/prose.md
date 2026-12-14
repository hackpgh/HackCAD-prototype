**Requirement.** A body marked ref is something to design around, such as the mill on its stand. It takes part in overlap checks and measurements, and in nothing else: not in files for the printer or the laser, not in the cut list, the order, the layout or the plans, and not in the bill of materials. Bought parts are not exported either, but they are in the bill of materials. Print plates take only print bodies, and cut lists only cut ones. If a member picks one body by hand and exports just that, they get it, whatever its process.

**Rationale.** TU-2 (SRC-15#p21). Exporting a hand-picked body is assumed: a clear request should not be refused.

**Verification.** GoogleTest on a project with one body of each process.
