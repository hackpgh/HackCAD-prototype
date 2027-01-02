---
id: SCR-HELP-02
title: Step card
status: active
version: pending
rev: 3
maturity: draft
area: HELP
serves: [F-TYPE-4, F-APP-4 (E3)]
satisfies: [F-TYPE-4.AC1, F-TYPE-4.AC2]
over: SCR-SHELL-02
source: [SRC-16#p5, SRC-16#p10, SRC-16#p11]
hash: facfb03f3520
pins: [definition@0.12.4]
---

E1: Numbered steps of the active tool | the tool's step list | top of the properties panel; done steps have a check mark, the current one, which is the first that is open, is bold
E2: Progress line, such as "Step 2 of 3 · Choose the joint" | the same list | a click opens the full card under it, and another closes it; "All steps done · Press Enter to finish" when nothing is open
E3: Why line under a recommended value | the recommendation | such as "1/8 in bit: the smallest inside corner is 1/16 in"
S1: state guided mode on, tool with several steps: → E1
S2: state learned: the tool has five or more steps and was used six times → E2 only
S5: state small panel: the list would take more than a quarter of the height of the panel → E2 instead, so that the fields stay in view
S6: state changing a step: an existing step of the history is opened again → no card
S3: state short tool: fewer than five steps and used six times → no card
S4: state guided mode off: → no card; E3 still shows
I1: entry: starting a tool with a step list while guided mode is on
I2: a step ticks when its result exists, not when a button is pressed; undoing it removes the tick. What was clicked in the view counts as soon as it is picked; a field counts once the member has set it and holds a value that can be used, so a value that was filled in and left as it was keeps its step open, which holds nothing up
I3: steps may be done in any order the tool allows; the card marks the first one not done
A1: "Step 1 done. Step 2: Choose the joint" is announced when a step ticks
