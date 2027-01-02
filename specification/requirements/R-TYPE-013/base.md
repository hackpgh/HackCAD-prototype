---
id: R-TYPE-013
title: Step cards
status: active
version: 0.2.0
rev: 0
page: REQ.TYPE
slot: reqs
order: 13
source: [F-TYPE-4.C2, F-TYPE-4.C4, F-APP-4.C3, SRC-16#p10, SRC-16#p11]
constrained_by: [A-HELP-1, A-UI-1]
design: [SCR-HELP-02, UC-HELP-01]
requires: [R-TYPE-009, R-APP-016]
hash: f98293a992b0
pins: [specification@0.21.4]
---

C1: A-HELP-1 MUST hold, for every tool with more than one step, an ordered step list in which each step has a text and a condition on the tool's state.
C2: A-UI-1 MUST show the list at the top of the properties panel while guided mode is on, with done steps ticked and the first open step marked.
C3: A-HELP-1 MUST tick a step when its condition holds, whatever the order, and untick it when it no longer holds.
C4: A-UI-1 MUST NOT block any field or button because a step is open, other than a commit that lacks an input.
C5: A-UI-1 MUST keep Why lines visible with guided mode off.
V1: Doing the steps of a tool in reverse order ticks them all.
<!-- file: TC-1.md -->
---
id: TC-1
title: Every multi-step tool has a card
verifies: [C1]
---

GoogleTest over the register.

**Given** all registered tools.
**When** those that need more than one input are listed.
**Then** each has a step list with at least two steps, a text of at most 60 characters per step, and a condition that is false at the start.
<!-- file: TC-2.md -->
---
id: TC-2
title: Any order
verifies: [C2, C3, C4, C5]
---

Qt Test, shell, with the split tool: 1 pick the body, 2 place the plane, 3 choose pins.

**Given** guided mode on and a body selected, so that step 1 is done.
**When** pins are chosen first, then the plane is placed, then the plane is cleared, and then guided mode is turned off.
**Then** the ticks are 1 and 3; then 1, 2 and 3; then 1 and 3, with 2 marked as next; no field was disabled; and at the end the card is gone and the Why line under the clearance is still there.
<!-- file: prose.md -->
**Requirement.** Tools with several steps, such as joinery, splitting for the bed and CAM operations, show a numbered card at the top of the properties panel while guided mode is on. Done steps are ticked and the first open one is marked. A step is ticked when its result is there, in whatever order, and unticked when it is undone. The card only informs; it never locks a field. The one-line reasons under recommended values stay, even with guided mode off.

How the card shrinks with experience is R-TYPE-014.

**Rationale.** A list of steps shows a newcomer how far they are, which single hints cannot (PT-2).

**Verification.** A check over the tool register and a Qt Test.
