---
id: R-CAM-008
title: Missing bit, its consequence and renumbering
status: active
version: 0.2.0
rev: 0
page: REQ.CAM
slot: reqs
order: 8
source: [F-CAM-3.AC3, F-CAM-3.AC5, F-CAM-3.C5, F-CAM-3.C6]
constrained_by: [A-CAM-1]
design: [SCR-CAM-02.E6, SCR-CAM-02.S2, SCR-CAM-02.I3, SCR-CAM-02.A2, SCR-CAM-06.E4]
requires: [R-CAM-006]
hash: 15a9011357ad
---

C1: A-CAM-1 MUST mark an operation "needs a bit" when no suitable bit is owned.
C2: A-CAM-1 MUST keep that state until the member accepts a substitute or adds a bit.
C3: A-CAM-1 MUST offer as substitutes only tools that can make the cut without removing material outside the shape allowed by the hole or pocket.
C4: A-CAM-1 MUST mark the one with the smallest effect as the safe choice.
C5: A-CAM-1 MUST state the effect of each substitute in one sentence with a number, taken from the substitution table for countersinks: a 90 degree bit for an 82 degree #10 flat head leaves the head about 0.01 in proud.
C6: A-CAM-1 MUST NOT change a tool without the member's action.
C7: A-CAM-1 MUST renumber the job's tools on request, in the order of first use from T1 without gaps.
C8: A-CAM-1 MUST update every operation, the setup sheet and the files that are posted afterwards.
C9: A-CAM-1 MUST mark the simulation out of date after a substitution, and the posted files out of date after renumbering.
V1: The countersink operation warns, the 90 degree V-bit clears the warning, and renumbering closes the gap.
<!-- file: TC-1.md -->
---
id: TC-1
title: The tutorial's countersink
verifies: [C1, C2, C5]
---

**Runner.** GoogleTest (core)

**Given** four #10 flat-head countersinks at 82 degrees, with no 82 degree countersink owned and a 90 degree V-bit owned.

**When** the operation is made.

**Then** its state is "needs a bit", and the offer reads 90 degree V-bit with 0.01 in proud, marked as the safe choice.
<!-- file: TC-2.md -->
---
id: TC-2
title: An unsafe substitute is not offered
verifies: [C3, C4]
---

**Runner.** GoogleTest (core)

**Given** a pocket 5 mm wide, with a 6.35 mm flat and a 3.175 mm flat owned.

**When** substitutes are listed.

**Then** only the 3.175 mm bit is offered.
<!-- file: TC-3.md -->
---
id: TC-3
title: Nothing changes without a click
verifies: [C6, C9]
---

**Runner.** GoogleTest (core)

**Given** the job from TC-1 with a clean simulation of its other operations.

**When** the job is saved, reopened and regenerated, and then the substitute is accepted.

**Then** the state is unchanged until the acceptance; afterwards the warning is gone and the simulation is out of date.
<!-- file: TC-4.md -->
---
id: TC-4
title: Renumber tools
verifies: [C7, C8, C9]
---

**Runner.** Qt Test (shell)

**Given** operations that use T1, T2, T3 and T5, with files already posted.

**When** Renumber tools is clicked.

**Then** the tools read T1 to T4 in the order of use in the list and on the setup sheet, and the posted files are marked as no longer matching.
<!-- file: prose.md -->
**Requirement.** When the right bit is not in the drawers, HackCAD offers the nearest usable one and says what it will do to the part. It never swaps a bit without asking.

- The toolpath engine must mark an operation "needs a bit" when no suitable bit is owned, and must keep that state until the member accepts a substitute or adds a bit.
- The toolpath engine must offer as substitutes only tools that can make the cut without removing material outside the shape allowed by the hole or pocket, and must mark the one with the smallest effect as the safe choice.
- The toolpath engine must state the effect of each substitute in one sentence with a number, taken from the substitution table for countersinks: a 90 degree bit for an 82 degree #10 flat head leaves the head about 0.01 in proud.
- The toolpath engine must not change a tool without the member's action.
- The toolpath engine must renumber the job's tools on request, in the order of first use from T1 without gaps, and must update every operation, the setup sheet and the files that are posted afterwards.
- The toolpath engine must mark the simulation out of date after a substitution, and the posted files out of date after renumbering.

**Rationale.** Members cannot judge a substitution by themselves (UF-33), and tool numbers that jump from T4 to T6 invite fitting the wrong bit (UF-37, SRC-20#p28). Silent swaps would hide the effect on the part.

**Verification.** GoogleTest covers the rules and the renumbering; Qt Test covers the card. The countersink operation warns, the 90 degree V-bit clears the warning, and renumbering closes the gap.
