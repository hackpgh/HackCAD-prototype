---
id: SCR-SHELL-08
title: Status block
status: active
version: 0.1.0
rev: 0
maturity: draft
area: SHELL
serves: [F-VIEW-5, F-VIEW-4 (E5)]
satisfies: [F-VIEW-5.AC1, F-VIEW-5.AC2, F-VIEW-5.AC3, F-VIEW-4.AC1]
over: SCR-SHELL-02
source: [SRC-16#p7, SRC-28#p20, SRC-28#p21, SRC-15#p33]
hash: ba5835505c57
pins: [definition@0.2.0]
---

E1: Pill, such as "2 REF · 2 free" | counts from the view | dashed outline; lower-right corner of the viewport; parts with a count of zero are left out
E2: "References" list | the reference overlays | name, source and linked state per row
E3: Row actions "Show/Hide" (eye), "Copy into sketch", "Remove" | — | "Copy into sketch" is enabled only while a sketch is open
E4: "Free parts" list | parts not fully placed | a click selects the part
E5: "See-through" line | the view | "Parts in front are see-through" while that is active
S1: state nothing to report: all counts are zero and nothing is see-through → no block
S2: state collapsed: → only E1
S3: state expanded: → E2 to E5 above E1; empty lists are left out
S4: state hidden reference: → its row is grey with a crossed eye and it still counts in E1
I1: entry: a click on E1, or B
I2: B, the pointer leaving the block, or a change of tool collapses it
I3: the state the member last chose is used when a project opens
I4: "Remove" acts at once and can be undone
A1: E1 is a button announced as "View status: 2 references, 2 free parts, collapsed"
<!-- file: prose.md -->
The one home for anything unusual about the view. It sits in the lower-right corner, where other overlays (the history preview, a tool's picture) stack above it, so the toolbar and the middle of the model stay free. Later areas add their own counts, such as unmade connections on a proto board.
