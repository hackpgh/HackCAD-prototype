---
id: DLG-LIB-04
title: Review a request or a suggestion
status: active
version: pending
rev: 2
area: LIB
maturity: draft
serves: [F-LIB-3]
satisfies: [F-LIB-3.AC3, F-LIB-3.AC6]
source: [SRC-15#p51, SRC-16#p15, SRC-25#p17]
hash: 4b34761f7a17
pins: [definition@0.11.2]
refs: [SCR-LIB-01]
---

E1: Request list | parts waiting for approval (admin), suggestions on one's own parts (owner) | name, author, date.
E2: Preview | the part's picture in the chosen size, a size chooser and the settings of that size | each size is built when it is chosen; the settings are shown, not changed.
E3: What changed | for a new version | changed settings, sizes and values, old and new.
E4: Ask for approval, Reason, Return with reason, Approve | for the admin | the reason is required when returning; Ask for approval switches the space's setting.
E5: Take over, Close with reply | for the owner of a suggestion | Take over opens the attached copy for editing.
S1: empty: "Nothing to review".
S2: the part cannot be built here: red mark, and Approve is off.
S3: a change cannot be written to the space folder: a line at the bottom with the reason.
I1: entry: the badge on the Space chip in SCR-LIB-01.
A1: the list is usable by keyboard, with the state of each entry announced.
