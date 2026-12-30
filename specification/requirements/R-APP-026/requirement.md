---
id: R-APP-026
title: Scale, themes, contrast and motion
status: active
version: pending
rev: 4
page: REQ.APP
slot: reqs
order: 26
source: [F-APP-5.AC5, F-APP-5.C5, SRC-15#p58, SRC-16#p8, SRC-16#p10, SRC-16#p35]
constrained_by: [A-UI-1, A-REND-1]
design: [UXR-SHELL-002, UXR-SHELL-004, DLG-SHELL-03.E1]
requires: [R-TYPE-004]
hash: 4dbfb67bad8b
pins: [specification@0.21.4]
refs: [A-REND-1, A-UI-1]
---

C1: A-UI-1 MUST scale the interface from 100 % to 200 % in steps of 25 %, on top of the system's own scaling, at once and without a restart.
C2: A-UI-1 MUST keep every control reachable and no text cut off at 200 % in a 1280 × 800 window, by scrolling or collapsing where needed.
C3: A-UI-1 MUST offer the themes light, dark, high contrast and "System", and A-REND-1 MUST use the same theme in the viewport.
C4: A-UI-1 MUST keep text contrast at 4.5:1 or more and geometry outlines at 3:1 or more in every theme.
C5: A-UI-1 MUST pair every colour state with the shape, line style or icon the design gives it.
C6: A-REND-1 MUST cut instead of animating camera moves, and playback MUST step, when the system asks for reduced motion.
C7: A-UI-1 MUST make hit targets at least 24 × 24 px at 100 %.
C8: A-UI-1 MUST draw the edge of every enabled tick box, radio button and field at 3:1 or more to the ground it stands on, with and without the keyboard focus, in every theme.
V1: Screens in greyscale still show each state.
