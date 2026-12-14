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
