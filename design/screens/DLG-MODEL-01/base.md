---
id: DLG-MODEL-01
title: Error coach for a step
status: active
version: 0.1.0
rev: 0
area: MODEL
maturity: draft
serves: [F-HIST-2]
satisfies: [F-HIST-2.AC3, F-HIST-2.AC4, F-HIST-2.AC5, F-HIST-2.AC6]
over: SCR-MODEL-02
source: [SRC-16#p6, SRC-16#p11, SRC-16#p14, SRC-15#p61]
hash: 788fa874591b
pins: [definition@0.2.0]
---

E1: Title | the step and what is wrong | "Fillet 2 could not be built".
E2: Cause | one sentence with the measured reason | "The radius 5 mm is larger than the 3 mm wall beside this edge."
E3: First fix | a value that was tested and builds | "Try 1.5 mm".
E4: Edit | button | opens the step's panel with the failing field selected.
E5: Suppress | button | skips the step and builds the later ones.
E6: Undo last change | link | takes back the edit that caused the failure.
E7: Missing item list | one row per lost face or edge of the step | "Edge between Top face and Side 3 · was made by Extrude 1", with "Use this one" and "Pick another".
E8: Closest match | the best candidate, outlined in amber in the viewport with a dashed line from where the old one was | shown while its row is selected.
E9: Looks right / Pick another | for a step that was matched by likeness | confirm or replace the match.
S1: cannot be built: E1 to E6.
S2: missing face or edge: E1, E2, E7, E8, E4, E5 and E6; E3 is hidden.
S3: nothing similar: E7 says "Nothing similar was found · click an edge in the model", and "Use this one" is hidden.
S4: likely match: title "Check Fillet 2", cause "One edge was matched by likeness after Sketch 1 changed", and E9.
S5: the maker is switched off: cause "Extrude 1, which made this edge, is suppressed", first fix "Switch Extrude 1 on".
S6: no value works: E3 is replaced by the alternative, for example "Use a chamfer instead", or is hidden when there is none.
I1: entry: Fix or Check on a step or chip. The coach is a card beside the step, not a modal window; the viewport stays usable.
I2: picking: the viewport shows the part as it is just before this step, and only faces or only edges, whichever the step needs, can be picked; after the pick or Esc the last good model returns.
I3: choosing a fix closes the card when the step builds; if another step then fails, the card moves to it.
I4: Esc closes the card; the step keeps its mark.
A1: the card takes the focus when opened; each button states its effect ("Try 1.5 millimetres and rebuild").
A2: candidates can be stepped through with the arrow keys, and each is named ("Edge between Top face and Side 4").
<!-- file: prose.md -->
The error coach explains one failed or doubtful step at a time. It always offers a way out: a value that works or the closest match, Edit, Suppress, and Undo. A suggested value has been tried in the background before it is shown.

When a step lost a face or edge, the card says in plain words which one and which step made it, and points at the closest match. While the member picks, the viewport shows the part as it is just before the failed step, because only those faces and edges can be used. When HackCAD already used a likely match, the card asks the member to confirm it.
