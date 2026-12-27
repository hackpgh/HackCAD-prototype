---
id: R-WOOD-005
title: Dado, rabbet and box joints
status: active
version: 0.2.0
rev: 0
page: REQ.WOOD
slot: reqs
order: 5
source: [F-WOOD-3.C1, F-WOOD-3.C2, F-WOOD-3.AC1, F-WOOD-3.AC4, F-WOOD-3.AC5]
constrained_by: [A-EVAL-1, A-KERN-1, M-FEAT-1]
design: [SCR-WOOD-03.E1, SCR-WOOD-03.E2, SCR-WOOD-03.E3, SCR-WOOD-03.S1, SCR-WOOD-03.S2, SCR-WOOD-03.I2, SCR-WOOD-03.I3, SCR-WOOD-03.I4, SCR-WOOD-03.I1]
requires: [R-WOOD-003]
hash: b915f81deb99
pins: [specification@0.20.9]
---

C1: A-EVAL-1 MUST evaluate a joint as one history feature that changes both parts, and remove it from both when it is undone, suppressed or deleted.
C2: A-EVAL-1 MUST cut for a dado a groove in the first part as wide as the second part's real thickness plus the fit gap, 1/4 in deep by default, and lengthen the second part by that depth into the groove.
C3: A-EVAL-1 MUST cut for a rabbet a step along the end of the first part, as wide as the second part's real thickness plus the fit gap and half the first part's thickness deep by default, and lengthen the second part to fill it.
C4: A-EVAL-1 MUST cut for a box joint matching fingers along the shared corner of two parts, filling the width with the largest odd number of equal fingers that are not narrower than the thinner part's thickness; the member can set another odd number.
C5: A-EVAL-1 MUST use a fit gap of 0 in by default and accept 0 to 1/16 in, shared equally by both sides of the groove or finger.
C6: A-EVAL-1 MUST take sizes from the parts' real thickness, and recompute the joint when a part's thickness, position or size changes.
C7: A-EVAL-1 MUST refuse a joint of parts that do not meet within 1/64 in, or a depth that leaves less than 1/16 in of wood, and give the reason.
V1: Each joint changes both parts by the stated sizes, the parts touch without overlapping, and the joint follows a change of stock.
<!-- file: TC-1.md -->
---
id: TC-1
title: Shelf in a dado
verifies: [C1, C2]
---

GoogleTest.

**Given** two sides 10 × 30 in of 0.71 in plywood, 24 in apart inside, and a shelf 24 × 10 between them,
**when** a dado is made at both ends,
**then** each side has a groove 0.71 wide, 1/4 deep and 10 long, the shelf is 24.5 in long, the overlap volume is 0, and undoing one joint gives 24.25.
<!-- file: TC-2.md -->
---
id: TC-2
title: Rabbet and box joint
verifies: [C3, C4]
---

GoogleTest.

**Given** two parts of 1/2 in plywood (actual 0.5 in for the test) meeting at a corner, 4 in wide,
**when** a rabbet, and separately a box joint, is made,
**then** the rabbet is 0.5 wide and 0.25 deep; the box joint has 7 fingers of 4/7 in (0.5714), alternating between the parts; overlap is 0 in both.
<!-- file: TC-3.md -->
---
id: TC-3
title: New thickness, fit gap
verifies: [C5, C6]
---

GoogleTest.

**Given** the shelf of TC-1,
**when** the stock's thickness becomes 0.75, and then a fit gap of 1/32 is set,
**then** the groove is 0.75, then 0.78125 in wide with 1/64 in free on each side; a gap of 1/8 is refused.
<!-- file: TC-4.md -->
---
id: TC-4
title: Refusals
verifies: [C7]
---

GoogleTest.

**Given** two parts 1/8 in apart, and a dado 0.68 in deep in a 0.71 in side,
**when** each joint is asked for,
**then** both are refused, the first with "The parts don't meet", the second naming the 1/16 in that must remain.
<!-- file: prose.md -->
**Requirement.** A joint is one step that changes two parts; undoing it restores both.

- **Dado:** a groove in one part, as wide as the other part really is thick, 1/4 in deep. The other part gets 1/4 in longer and fills it.
- **Rabbet:** a step at the end of one part, as wide as the other part is thick and half its own thickness deep. The other part gets longer to fill it.
- **Box joint:** matching fingers along a corner. There are as many equal fingers as fit, always an odd number, with none narrower than the thinner part is thick.

All these sizes can be changed. A fit gap from 0 to 1/16 in can be added for a looser joint; it starts at 0. When the stock or a part changes, the joint is worked out again. Parts must meet (within 1/64 in), and at least 1/16 in of wood must remain below a groove.

**Rationale.** Width from the real thickness is from SRC-23#p6. The depths, the finger rule and the limits are assumed, from common shop practice, and can be changed in the panel.

**Verification.** GoogleTest on volumes and contact.
