---
id: SCR-SHELL-08
title: Status block
status: active
version: 0.17.4
rev: 6
maturity: draft
area: SHELL
serves: [F-VIEW-5, F-VIEW-4 (E5)]
satisfies: [F-VIEW-5.AC1, F-VIEW-5.AC2, F-VIEW-5.AC3, F-VIEW-4.AC1, F-VIEW-5.AC4]
over: SCR-SHELL-02
source: [SRC-16#p7, SRC-28#p20, SRC-28#p21, SRC-15#p33]
hash: 1f0bb59faba3
pins: [definition@0.12.4]
---

E1: Pill, such as "2 REF · 2 free" | counts from the view | dashed outline; lower-right corner of the viewport; parts with a count of zero are left out
E2: "References" list | the reference overlays | name, source and "linked" per row, "Source lost" when its source is gone, or "Library part" for the shape of a part, which is linked to nothing; a list too long for the room above E1 scrolls
E3: Row actions: an eye that hides or shows it, "Copy into sketch", "Remove" | — | references are listed only while their sketch is open, so all three can always be used
E4: "Free parts" list | parts not fully placed | a click selects the part. Free parts are not counted yet, so the list and "free" in E1 are not there (#105)
E5: "See-through" line | the view | "Parts in front are see-through: 1" with their number, and under it their names, at most 12 and then "3 more", while that is active; E1 says "1 see-through"
S1: state nothing to report: all counts are zero and nothing is see-through → no block
S2: state collapsed: → only E1
S3: state expanded: → E2 to E5 above E1; empty lists are left out
S4: state hidden reference: → its row is grey with a closed eye and it still counts in E1
I1: entry: a click on E1, B, or View ▸ View status; without a list there is nothing to open and the menu item is grey
I2: B, a click on E1, a change of tool, or the pointer leaving the block for 150 ms collapses it
I3: the state the member last chose with I1 or B is used when a project opens; a collapse by I2's pointer or tool does not change it
I4: "Remove" acts at once and can be undone
I5: a click on a see-through part picks the selected part when that lies behind it, else the see-through part; parts turn see-through in Model and Assembly, in the two shaded display modes only
A1: E1 is a button announced as "View status: 2 references, 2 free parts, collapsed"
