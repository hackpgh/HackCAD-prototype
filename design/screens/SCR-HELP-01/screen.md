---
id: SCR-HELP-01
title: Hint bar
status: active
version: 0.16.10
rev: 2
maturity: draft
area: HELP
serves: [F-APP-4, F-TYPE-4 (S2 S3)]
satisfies: [F-APP-4.AC1, F-TYPE-4.AC2]
over: SCR-SHELL-02
source: [SRC-16#p5, SRC-16#p6, SRC-16#p10, SRC-16#p11]
hash: f5b9173c2b2d
pins: [definition@0.11.2, design@0.16.15]
refs: [DLG-MODEL-01, R-TYPE-014, SCR-HELP-03, SCR-SHELL-02]
---

E1: Hint sentence with its shortcut, such as "Click a flat face or a plane to sketch on · Esc ends it · S" | the active tool, its state and the selection | one sentence of at most 90 characters in the hint row of SCR-SHELL-02, at the bottom of the viewport above the timeline; while a tool is active its shortcut follows " · " at the end
E2: Choice buttons inside the bar | the active tool | up to three small buttons right of the sentence, such as "Yes · No · Always" for "Select the matching one too?"; the tool hears which one is clicked; no tool offers choices yet
E3: Coach line | the last failure | not built: the coach opens as the card DLG-MODEL-01 (SCR-HELP-03), and the status bar says "1 step to check"
E4: Reason of a recommendation | the value that HackCAD recommends | one line under the value in the properties panel, such as "fits the M3 screw"; it goes when the member types a value of their own
S1: state no tool, nothing selected: → the first action for this workspace, such as "Press S, then click a plane or a face to start a sketch" in an empty project, and "Click to select · Drag turns the view · Option + drag moves it · Shift + drag for a box" otherwise
S2: state learned: the tool was used three times → a short form, such as "Click an edge" (R-TYPE-014; not built yet)
S3: state known: guided mode is off → no hint, except where the mode needs one; E2 still shows (counting uses is R-TYPE-014, not built yet)
S4: state slow preview: → "Large model: the preview updates when you let go" (not built yet)
S5: state illustrated hint: the tool has an animation or a note, such as an eccentric spacer → a small picture plays beside the sentence (not built yet)
I1: entry: always present in SCR-SHELL-02
I2: the sentence changes as soon as the step it asks for is done
I3: F1 opens the help topic of the active tool (not built yet)
A1: a new hint is announced politely after 0.5 s without another change (not built yet: the sentence is the accessible text of the hint row)
A2: with reduced motion, S5 shows the first and last picture side by side
