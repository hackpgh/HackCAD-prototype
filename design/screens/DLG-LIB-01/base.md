---
id: DLG-LIB-01
title: Publish as template
status: active
version: 0.1.0
rev: 0
area: LIB
maturity: draft
serves: [F-LIB-3]
satisfies: [F-LIB-3.AC1, F-LIB-3.AC2, F-LIB-3.AC3]
source: [SRC-16#p15, SRC-18#p31, SRC-25#p17]
hash: 93e61f9e793c
pins: [definition@0.2.0]
---

E1: Name, shelf and tags | fields | the shelf list comes from the chosen library.
E2: Library | My library or the space's library | the space's name is shown.
E3: Settings others can change | one row per parameter with a tick, a label, and an optional smallest and largest value | unticked ones show a lock.
E4: Sizes | table of named rows | one column per ticked setting; each row is built in the background and gets a tick or a red mark.
E5: Snap points | list with names | click a hole, axis or face in the viewport to add one.
E6: Cuts into its host | steps picked as the footprint | optional.
E7: Dimension source | field | "Measured by me" or a link.
E8: Picture | taken from the current view | "Take again".
E9: Publish | button | "Send for approval" when the space asks for approval.
S1: no parameters: "Add at least one parameter to let others change the size", with a link to Parameters; publishing with everything locked is possible.
S2: a size fails: the row is red with the failing step; Publish is off.
S3: the name exists on the shelf: the owner can publish a new version; other members must pick another name.
S4: library not writable: "You can't write to the space library · Save to My library".
I1: entry: Library ▸ Publish as template, or Make template in the Parameters panel.
A1: the tables can be filled by keyboard.
<!-- file: prose.md -->
The dialog asks what others may change; everything else is locked. All named sizes are built before anything is published.
