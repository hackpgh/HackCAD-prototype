---
id: R-PRM-016
title: Export every variant with names built from its values
status: active
version: 0.2.0
rev: 0
page: REQ.PRM
slot: reqs
order: 16
source: [F-PRM-3.C4, F-PRM-3.C5, F-PRM-3.AC3, F-PRM-3.AC4]
constrained_by: [A-DOC-1, A-UI-1, A-XCH-1]
requires: [R-PRM-014]
design: [DLG-PARAM-04]
hash: b097cfc0d514
pins: [specification@0.10.28]
---

C1: A-XCH-1 MUST write one file per variant, in 3MF or STL, into the chosen folder.
C2: A-XCH-1 MUST replace {name} in the file name pattern by that parameter's value in the variant, and {variant} by the variant's name.
C3: A-XCH-1 MUST write a value in a file name without its unit, in project units, rounded to two decimals without trailing zeros, with yes or no for a yes/no value.
C4: A-XCH-1 MUST replace each of the characters / \ : * ? " < > | in a finished name by -.
C5: A-UI-1 MUST insert {name} at the cursor when the button of a parameter above the name field is clicked.
C6: A-UI-1 MUST show every finished file name while the pattern is being typed, and disable Export for an unknown name, an empty result, or two equal names, with the reason.
C7: A-XCH-1 MUST write each other part that is ticked under Include once, with its own name pattern, which starts as the part's name in lower case with - for spaces.
C8: A-XCH-1 MUST leave out a variant that cannot be built, write all the others, and report the reason.
C9: A-UI-1 MUST ask before files are replaced.
C10: A-DOC-1 MUST leave the project unchanged by the export.
V1: The five files of SRC-25 step 14 are written, and their names and contents are checked.
