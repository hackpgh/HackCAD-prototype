---
id: R-LIB-008.CR-2
target: R-LIB-008
kind: revision
version: pending
date: 2026-12-25
issue: 341
summary: approval for the space library is off until a space turns it on, in Settings (#341, SRC-45)
from: d3031fc776a1
to: df47ed4e85eb
---

## Clauses

@ meta.source
- [F-LIB-3.AC3, F-LIB-3.AC1, F-LIB-3.C2]
+ [SRC-45, F-LIB-3.AC3, F-LIB-3.AC1, F-LIB-3.C2]
@ meta.design
- [DLG-LIB-04.E1, DLG-LIB-04.E2, DLG-LIB-04.E3, DLG-LIB-04.E4, DLG-LIB-04.S1, DLG-LIB-04.S2, DLG-LIB-04.I1, SCR-LIB-01.S5]
+ [DLG-LIB-04.E1, DLG-LIB-04.E2, DLG-LIB-04.E3, DLG-LIB-04.E4, DLG-LIB-04.S1, DLG-LIB-04.S2, DLG-LIB-04.I1, SCR-LIB-01.S5, SCR-LIB-01.E8, DLG-SHELL-03.E8]
@ C1 edit
~ A-LIB-1 [-MUST-]{+MUST, in a space that asks for approval,+} put a part sent to the space library into its folder for requests, and show it only to its owner ("Waiting for approval") and to the admin.
@ C6 edit
~ A-LIB-1 MUST hold the space's setting "Ask for [-approval", on by default,-]{+approval"+} in the approved folder, so that only the admin changes [-it;-]{+it, and take it as off when the folder holds no such setting;+} when it is off, [-parts-]{+parts, templates and samples+} MUST go to the shelf at once.
@ C8 insert after C7
+ A-UI-1 MUST let the admin switch "Ask for approval" in Settings, show it there to others as it is set, and show the badge for reviews only while something waits.
@ C9 insert after C8
+ A-LIB-1 MUST keep parts that already wait when approval is switched off as requests that the admin can still approve or return.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -8,3 +8,3 @@
 
-**Given** member, second member and admin.
+**Given** member, second member and admin, in a space with "Ask for approval" on.
 
--- a/TC-3.md
+++ b/TC-3.md
@@ -3,3 +3,3 @@
 title: Without approval
-verifies: [C6]
+verifies: [C6, C9]
 ---
@@ -8,6 +8,6 @@
 
-**Given** a space with "Ask for approval" off.
+**Given** a new space folder without a setting; one whose stored setting is on; and one with a part waiting, in which the setting is then switched off.
 
-**When** a member publishes a part.
+**When** a member publishes a part, a template and a sample to each.
 
-**Then** the second member sees it after the next read of the folder.
+**Then** in the first and the third the second member sees them after the next read of the folder; in the second they wait; the part that waited in the third is still a request and can be approved.
--- /dev/null
+++ b/TC-4.md
@@ -0,0 +1,13 @@
+---
+id: TC-4
+title: The switch in Settings
+verifies: [C8]
+---
+
+Framework: Qt Test.
+
+**Given** a reachable space folder, once for an admin and once for a member who may not write to its approved folder.
+
+**When** Settings is opened on Files; the admin ticks "Ask for approval" and the member publishes a part; the admin approves it.
+
+**Then** the box is not ticked at first; the member sees it disabled with the reason; the button in the publish dialog then says "Send for approval"; the badge appears with 1 and is gone after the approval.
--- a/prose.md
+++ b/prose.md
@@ -1,4 +1,4 @@
-**Requirement.** A part sent to the space library first waits in a folder for requests. Only its owner and the admin see it. The admin opens it, tries its settings, compares it with the earlier version, and approves it or returns it with a reason. Approved parts appear on the shelf for everyone. A part that does not build on the admin's computer cannot be approved. Who is an admin is decided by the network drive: whoever may write to the folder of approved parts. A space can switch approval off; parts then appear at once. A replaced version is kept.
+**Requirement.** A part published to the space library is on the shelf for everyone at once, unless the space asks for approval. Then it first waits in a folder for requests. Only its owner and the admin see it. The admin opens it, tries its settings, compares it with the earlier version, and approves it or returns it with a reason. Approved parts appear on the shelf for everyone. A part that does not build on the admin's computer cannot be approved. Who is an admin is decided by the network drive: whoever may write to the folder of approved parts. Approval is off until an admin turns it on in Settings, for the whole space; a choice that a space already stored stays. Parts that wait when it is switched off again stay requests. A replaced version is kept.
 
-**Rationale.** The sources differ here: the tutorial shows the part on the shelf at once (SRC-25#p17), the UX design has the admin approve it (SRC-16#p15). Approval protects a shelf that everyone relies on, and the switch serves small spaces. Using folder permissions avoids accounts and passwords in HackCAD (assumed).
+**Rationale.** The sources differ here: the tutorial shows the part on the shelf at once (SRC-25#p17), the UX design has the admin approve it (SRC-16#p15). The space library is expected to be an open network share, and a makerspace has nobody to approve parts, so the shelf at once is the default (SRC-45). Approval serves those who need the control, for example a business. Using folder permissions avoids accounts and passwords in HackCAD (assumed).
 
```
