---
id: SCR-HELP-01
title: Hint bar
status: active
version: 0.1.0
rev: 0
maturity: draft
area: HELP
serves: [F-APP-4, F-TYPE-4 (S2 S3)]
satisfies: [F-APP-4.AC1, F-TYPE-4.AC2]
over: SCR-SHELL-02
source: [SRC-16#p5, SRC-16#p6, SRC-16#p10, SRC-16#p11]
hash: 2285b4cb70e7
pins: [definition@0.2.0]
---

E1: Hint sentence with its shortcut, such as "Click a face to sketch on it · S" | the active tool, its state and the selection | one sentence; bottom of the viewport, above the timeline
E2: Choice buttons inside the bar | the active tool | such as "Select the matching one too?" or "Show all · Dimensions only · None" in a sketch
E3: Coach line | the last failure | a warning triangle and the first sentence of SCR-HELP-03 with "Show"
E4: "Why" link | the recommendation being shown | opens the one-line reason
S1: state no tool, nothing selected: → the first action for this workspace, such as "Click a plane or a face to start"
S2: state learned: the tool was used three times → a short form, such as "Click an edge"
S3: state known: the tool was used six times, or guided mode is off → no hint; E2 and E3 still show
S4: state slow preview: → "Large model: the preview updates when you let go"
S5: state illustrated hint: the tool has an animation or a note, such as an eccentric spacer → a small picture plays beside the sentence
I1: entry: always present in SCR-SHELL-02
I2: the sentence changes as soon as the step it asks for is done
I3: F1 opens the help topic of the active tool
A1: a new hint is announced politely after 0.5 s without another change
A2: with reduced motion, S5 shows the first and last picture side by side
<!-- file: prose.md -->
One sentence on what to do next. It also carries small choices that belong to the active tool, so no dialog is needed. Questions and failures are information, not instruction, so they stay after the hints have faded.
