---
id: DLG-LIB-04
title: Review a request or a suggestion
status: active
version: 0.17.0
rev: 4
area: LIB
maturity: draft
serves: [F-LIB-3]
satisfies: [F-LIB-3.AC3, F-LIB-3.AC6]
source: [SRC-15#p51, SRC-16#p15, SRC-25#p17]
hash: 38ea0d8dbe3b
pins: [definition@0.12.1, design@0.17.1]
refs: [DLG-SHELL-03, SCR-LIB-01]
---

E1: Request list | parts waiting for approval (admin only), and below them the suggestions on one's own parts (owner) | name, author, date; an owner who is not the admin sees only the suggestions.
E2: Preview | the part's picture in the chosen size, a size chooser and the settings of that size | each size is built when it is chosen; the settings are shown, not changed.
E3: What changed | for a new version | changed settings, sizes and values, old and new.
E4: Reason, Return with reason, Approve | for the admin | the reason is required when returning; whether the space asks for approval is set in DLG-SHELL-03.
E5: Suggestion text, Take over, Reply, Close with reply | for the owner of a suggestion | Take over saves the attached copy as a project in the member's suggestions folder, opens it (asking to save the open project first) and marks the suggestion taken; it is off when no copy is attached; Close needs a reply.
S1: empty: "Nothing to review".
S2: the part cannot be built here: red mark, and Approve is off.
S3: a change cannot be written to the space folder: a line at the bottom with the reason.
I1: entry: the badge on the Space chip in SCR-LIB-01, there only while a part waits for the admin or a suggestion for its owner.
A1: the list is usable by keyboard, with the state of each entry announced.
