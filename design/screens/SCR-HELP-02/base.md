---
id: SCR-HELP-02
title: Step card
status: active
version: 0.1.0
rev: 0
maturity: draft
area: HELP
serves: [F-TYPE-4, F-APP-4 (E3)]
satisfies: [F-TYPE-4.AC1, F-TYPE-4.AC2]
over: SCR-SHELL-02
source: [SRC-16#p5, SRC-16#p10, SRC-16#p11]
hash: 39f9a04614fb
pins: [definition@0.2.0]
---

E1: Numbered steps of the active tool | the tool's step list | top of the properties panel; done steps have a check mark, the current one is bold
E2: Progress line, such as "Step 3 of 6 · Pick the shelf" | the same list | a click opens the full card
E3: Why line under a recommended value | the recommendation | such as "1/8 in bit: the smallest inside corner is 1/16 in"
S1: state guided mode on, tool with several steps: → E1
S2: state learned: the tool has five or more steps and was used six times → E2 only
S3: state short tool: fewer than five steps and used six times → no card
S4: state guided mode off: → no card; E3 still shows
I1: entry: starting a tool with a step list while guided mode is on
I2: a step ticks when its result exists, not when a button is pressed; undoing it removes the tick
I3: steps may be done in any order the tool allows; the card marks the first one not done
A1: "Step 2 done. Step 3: pick the shelf" is announced when a step ticks
<!-- file: prose.md -->
For tools with more than one step, such as joinery, splitting for the bed and CAM operations. The card observes the member's work; it never blocks them.
