---
id: UXR-SHELL-004
title: Size, density and motion
status: active
version: 0.6.4
rev: 2
maturity: draft
area: SHELL
serves: [F-APP-5]
satisfies: [F-APP-5.AC5, F-APP-5.AC7]
source: [SRC-16#p10, SRC-16#p35, SRC-34]
hash: f6802d289fb9
pins: [definition@0.11.2, design@0.16.15]
---

C1: The app MUST use the system font, with tabular figures for numbers, at these sizes at 100 % scale, given in points and never in device pixels so that they hold at any display density: body text and the names on buttons and tools at the system's standard control size (13 pt on macOS, the desktop's default on Windows and Linux) and never smaller; secondary text, such as a tool's description, 1.5 pt smaller than body text and never smaller than 11 pt on macOS or 8 pt on Windows and Linux; panel titles 2 pt larger than body text.
C2: Viewport dimensions MUST be 12 px text on a halo.
C3: The smallest supported window MUST be 1280 × 800, and side panels MUST collapse to icon rails below 1440 px at 100 % scale, and at a larger scale below as many times that width.
C4: Hit targets MUST be at least 24 × 24 px.
C5: Every focused control MUST show a visible focus ring.
C6: When the system asks for reduced motion, camera moves MUST cut and playback MUST step.
C7: The name of a tool or control that cannot be used at the moment MUST keep a text contrast of at least 4.5:1, the secondary grey of the theme, and MUST be told apart by more than its colour: it has no hover highlight and pausing on it gives the reason.
V1: Layout tests at 1280 × 800, at 100 % and 200 %, in each theme, find nothing cut off or overlapping, and font checks at device pixel ratio 1 and 2 find the same point sizes.
