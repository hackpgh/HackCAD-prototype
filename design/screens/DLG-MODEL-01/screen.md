---
id: DLG-MODEL-01
title: Error coach for a step
status: active
version: 0.10.9
rev: 7
area: MODEL
maturity: draft
serves: [F-HIST-2]
satisfies: [F-HIST-2.AC3, F-HIST-2.AC4, F-HIST-2.AC5, F-HIST-2.AC6]
over: SCR-MODEL-02
source: [SRC-16#p6, SRC-16#p11, SRC-16#p14, SRC-15#p61]
hash: 7511f815e318
pins: [definition@0.5.1]
refs: [SCR-MODEL-01, SCR-MODEL-02]
---

E1: Title | the step and what is wrong | "Fillet 2 could not be built"; for a sketch, which keeps its last place, "Check Sketch 1" in amber.
E2: Cause | one or two sentences with the measured reason and what to do | "The radius 5 mm is larger than the 3 mm wall beside this edge."
E3: First fix | a value that was tested and builds | "Try 1.5 mm".
E4: Edit | button | opens the step's panel with the failing field selected, or the sketch; while a step has no panel yet, it is disabled and its tooltip says so.
E5: Suppress | button | switches the step off and builds the later ones, as Suppress on the step in the history bar (SCR-MODEL-02.E4); its tooltip names the step: Skips Extrude 1 and builds the later steps.
E6: Undo last change | button | takes back the last change; its tooltip names it.
E7: Missing item | a box with one lost face or edge at a time, with arrows and "1 of 3" when there are more | "Edge between Top face and Side 3 · was made by Extrude 1", under it "Closest match: Edge between Top face and Side 4 · 92 % alike", with "Use this one" and "Pick another", and for a shape that follows an edge "Keep its shape".
E8: Closest match | the best candidate, outlined in amber in the viewport with a dashed line from where the old one was, which is marked with a cross; further candidates have a thin outline | shown for the item in E7.
E9: Looks right / Pick another | in E7, for an item that was matched by likeness | "Looks right" accepts the match, "Pick another" replaces it.
S1: cannot be built: E1 to E6.
S2: missing face or edge: E1, E2, E7, E8, E4, E5 and E6; E3 is hidden.
S3: nothing similar: E7 says "Nothing similar was found · click an edge in the model" (or "a flat face"), "Use this one" is hidden, the button reads "Pick an edge", and picking has already started.
S4: likely match: title "Check Fillet 2", E2 says what was not found, E7 has the match and E9; a sketch stays where it was until the match is accepted.
S5: the maker is switched off: cause "Extrude 1, which made this edge, is suppressed", first fix "Switch Extrude 1 on".
S6: no value works: E3 is replaced by the alternative, for example "Use a chamfer instead", or is hidden when there is none.
S7: state narrow card: the card has to scroll because the view is small or the letters are wide → the buttons stand below each other, and the pager ("‹ 1 of 2 ›") of each text in E7 stands below its text, at the start of the line, with its own width, so the card needs less width and keeps clear of the widget in the corner of the view; nothing is smaller, and where the card does not scroll nothing changes
I1: entry: Fix in the banner of SCR-MODEL-01, its "1 step to check" in the status bar, or "Fix Fillet 2" and "Check Sketch 1" in the command search. The coach is a card at the lower left of the viewport, half as wide as that and at most 480, not a modal window; the viewport stays usable.
I2: picking: the viewport shows the part as it is just before this step, and only faces or only edges, whichever the step needs, can be picked; after the pick or Esc the last good model returns.
I3: choosing a fix closes the card when the step builds; if another step then fails, the card moves to it.
I4: Esc ends picking, and otherwise closes the card, as its ✕ does; the step keeps its mark.
A1: the card takes the focus when opened; each button states its effect ("Try 1.5 millimetres and rebuild").
A2: the up and down keys step through the candidates, and each is named ("Edge between Top face and Side 4"); the left and right keys and Tab go through the buttons.
