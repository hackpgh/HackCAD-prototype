---
id: SCR-HELP-01
title: Hint bar
status: active
version: pending
rev: 4
maturity: draft
area: HELP
serves: [F-APP-4, F-TYPE-4 (S2 S3)]
satisfies: [F-APP-4.AC1, F-TYPE-4.AC2]
over: SCR-SHELL-02
source: [SRC-16#p5, SRC-16#p6, SRC-16#p10, SRC-16#p11]
hash: 851190394b29
pins: [definition@0.12.4]
refs: [DLG-MODEL-01, SCR-HELP-03, SCR-SHELL-02]
---

E1: Hint sentence with its shortcut, such as "Click a flat face or a plane to sketch on · Esc ends it · S" | the active tool, its state and the selection | one sentence of at most 90 characters in the hint row of SCR-SHELL-02, at the bottom of the viewport above the timeline; while a tool is active its shortcut follows " · " at the end
E2: Choice buttons inside the bar | the active tool | up to three small buttons right of the sentence, such as "Yes · No · Always" for "Select the matching one too?"; the tool hears which one is clicked; the note on belt tension has "Twang test", which opens the help topic; no tool asks a question here yet
E3: Coach line | the last failure | not built: the coach opens as the card DLG-MODEL-01 (SCR-HELP-03), and the status bar says "1 step to check"
E4: Reason of a recommendation | the value that HackCAD recommends | one line under the value in the properties panel, such as "fits the M3 screw"; it goes when the member types a value of their own
S1: state no tool, nothing selected: → the first action for this workspace, such as "Press S, then click a plane or a face to start a sketch" in an empty project, and "Click to select · Drag turns the view · Option + drag moves it · Shift + drag for a box" otherwise
S2: state learned: the tool was used three to five times → a short form without the shortcut: the text of the first open step of its card, such as "Click the edges to round", and "Press Enter to finish" when all are done; used six times or more → no hint, except that the short form stays while the tool waits for a click without which it cannot go on; hints of a workspace and of drawing in a sketch do not fade
S3: state known: guided mode is off → no hint, except where the mode needs one, which is then the full one however often the tool was used
S4: state slow preview: → "Large model: the preview updates when you let go" (not built yet)
S5: state illustrated hint: the tool has an animation or a note, such as an eccentric spacer → a small picture plays twice left of the sentence and stays at its end, and a click plays it again; it shows with the V-wheel kit that has an eccentric spacer, just inserted or selected while no tool is on; the note on belt tension has no picture
I1: entry: always present in SCR-SHELL-02
I2: the sentence changes as soon as the step it asks for is done
I3: F1 opens the help topic of the active tool (not built yet)
A1: a new hint is announced politely after 0.5 s without another change (not built yet: the sentence is the accessible text of the hint row)
A2: with reduced motion, S5 shows the first and last picture side by side
