---
id: R-LIB-008
title: Approve parts for the space library
status: active
version: 0.2.0
rev: 0
page: REQ.LIB
slot: reqs
order: 8
requires: [R-LIB-007]
source: [F-LIB-3.AC3, F-LIB-3.AC1, F-LIB-3.C2]
constrained_by: [A-LIB-1, A-PROF-1, A-UI-1]
design: [DLG-LIB-04.E1, DLG-LIB-04.E2, DLG-LIB-04.E3, DLG-LIB-04.E4, DLG-LIB-04.S1, DLG-LIB-04.S2, DLG-LIB-04.I1, SCR-LIB-01.S5]
hash: 5c86fd591ccf
pins: [specification@0.20.18]
---

C1: A-LIB-1 MUST put a part sent to the space library into its folder for requests, and show it only to its owner ("Waiting for approval") and to the admin.
C2: A-LIB-1 MUST treat as admin who can write to the approved folder of the space library, by the permissions of the network drive.
C3: A-UI-1 MUST let the admin try the part and its settings, approve it, or return it with a reason that is not empty.
C4: A-LIB-1 MUST move an approved part to its shelf for everyone, and a returned one back to its owner with the reason.
C5: A-LIB-1 MUST refuse approval of a part that does not build on the admin's computer.
C6: A-PROF-1 MUST hold the space's setting "Ask for approval", on by default; when it is off, parts MUST go to the shelf at once.
C7: A-LIB-1 MUST keep the earlier version of a part that is replaced, so that it can be brought back.
V1: A request goes through approval and return with two user accounts.
<!-- file: TC-1.md -->
---
id: TC-1
title: From request to shelf
verifies: [C1, C2, C3, C4]
---

GoogleTest with two temporary folders, one of them read-only for the member.

**Given** member, second member and admin.

**When** the member sends a bin; the second member looks; the admin returns it without a reason, then with one; the member sends it again and the admin approves.

**Then** the second member sees it only after the approval; returning without a reason is refused; the reason reaches the owner.
<!-- file: TC-2.md -->
---
id: TC-2
title: Broken part and earlier version
verifies: [C5, C7]
---

GoogleTest.

**Given** a request whose second size fails, and an approved version 1 of another part.

**When** approval of the first is tried; version 2 of the other is approved and version 1 brought back.

**Then** the first stays a request with the failing size named; version 1 is on the shelf again.
<!-- file: TC-3.md -->
---
id: TC-3
title: Without approval
verifies: [C6]
---

GoogleTest.

**Given** a space with "Ask for approval" off.

**When** a member publishes a part.

**Then** the second member sees it after the next read of the folder.
<!-- file: prose.md -->
**Requirement.** A part sent to the space library first waits in a folder for requests. Only its owner and the admin see it. The admin opens it, tries its settings, compares it with the earlier version, and approves it or returns it with a reason. Approved parts appear on the shelf for everyone. A part that does not build on the admin's computer cannot be approved. Who is an admin is decided by the network drive: whoever may write to the folder of approved parts. A space can switch approval off; parts then appear at once. A replaced version is kept.

**Rationale.** The sources differ here: the tutorial shows the part on the shelf at once (SRC-25#p17), the UX design has the admin approve it (SRC-16#p15). Approval protects a shelf that everyone relies on, and the switch serves small spaces. Using folder permissions avoids accounts and passwords in HackCAD (assumed).

**Verification.** Two accounts with different folder rights.
