---
id: R-TYPE-014
title: Hints fade with success
status: active
version: 0.2.0
rev: 0
page: REQ.TYPE
slot: reqs
order: 14
source: [F-TYPE-4.AC2, F-TYPE-4.C3, F-TYPE-4.C4, SRC-16#p11]
constrained_by: [A-HELP-1]
design: [UXR-HELP-001, FL-HELP-01, SCR-HELP-01.S2, SCR-HELP-01.S3, SCR-HELP-02.S2, SCR-HELP-02.S3]
requires: [R-TYPE-013]
hash: 203a2f1a3196
---

C1: A-HELP-1 MUST count a tool's successful uses per member: a commit that is not undone as the next action.
C2: A-HELP-1 MUST show a tool's full hint for the first three uses, the short form for the next three, and none after six.
C3: A-HELP-1 MUST show the card of a tool with five or more steps as one progress line after six successful uses, and the card of a shorter tool not at all.
C4: A-HELP-1 MUST NOT shorten or hide error coach messages, Why lines, questions and warnings.
C5: A-HELP-1 MUST set all counts of the member to zero on Help ▸ "Reset hints".
V1: The 4th and 7th use of one tool differ from the 1st; another tool is unaffected.
<!-- file: TC-1.md -->
---
id: TC-1
title: Three, six, gone
verifies: [C1, C2, C5]
---

GoogleTest.

**Given** a new member.
**When** Fillet is committed seven times, the second of them undone at once and done again; the hint is requested at each start; then Extrude's hint is requested; and then hints are reset.
**Then** the undone use is not counted; uses 1 to 3 have the full hint, 4 to 6 the short one; the seventh counted start has none; Extrude has the full hint; and after the reset Fillet has it again.
<!-- file: TC-2.md -->
---
id: TC-2
title: Cards and information
verifies: [C3, C4]
---

Qt Test, shell.

**Given** a tool with six steps and one with three, each used six times, and guided mode on.
**When** each is started, and then given a value that fails.
**Then** the first shows "Step 1 of 6 · …"; the second shows no card; and both show the error coach and their Why lines in full.
<!-- file: prose.md -->
**Requirement.** For each member and tool, HackCAD counts successful uses: a commit that is not undone straight away (definition assumed). The hint is complete for the first three uses, short for the next three, and gone after six. The step card of a tool with five or more steps becomes a single progress line after six uses; shorter cards disappear. Error messages, reasons, questions and warnings never fade. Help ▸ "Reset hints" starts the member's counts again.

**Rationale.** Guidance that does not fade gets switched off, and then it is missing for the next unfamiliar tool (SRC-16#p11).

**Verification.** GoogleTest on the counting, Qt Test on one tool.
