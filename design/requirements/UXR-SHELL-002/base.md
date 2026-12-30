---
id: UXR-SHELL-002
title: Colour roles, never colour alone
status: active
version: 0.1.0
rev: 0
maturity: draft
area: SHELL
serves: [F-APP-5]
satisfies: [F-APP-5.AC5]
source: [SRC-16#p8, SRC-16#p9, SRC-16#p35, SRC-18#p1]
hash: 3924c0dc7499
pins: [definition@0.11.2, design@0.16.15]
---

C1: Colours MUST keep one meaning: blue accent for selection and active tool, light blue for hover, red for errors, amber for warnings and for editing an earlier step, green for valid, violet only for reference overlays, orange for what a step changed, neutral grey for reference objects.
C2: Every colour state MUST also have its paired cue: thicker outline (selected), thin outline (hover), dashed edges (preview), warning triangle (error), exclamation circle (warning), check mark (valid), "REF" label and dashes (reference overlay), lock icon (reference object).
C3: Text MUST have a contrast of at least 4.5:1 and geometry outlines at least 3:1 in every theme.
C4: A value that comes from a parameter MUST be purple and show its name.
V1: Screenshots of each state in greyscale are still told apart; contrast is measured per theme.
<!-- file: prose.md -->
Colour-blind members and printed screenshots must read the same as the colour screen. Purple text is always a parameter value; violet dashed lines are always a reference.
