---
id: SCR-SHELL-09
title: Appearance panel
status: active
version: 0.16.7
rev: 2
maturity: draft
area: SHELL
serves: [F-VIEW-6]
satisfies: [F-VIEW-6.AC1, F-VIEW-6.AC2, F-VIEW-6.AC4]
over: SCR-SHELL-02
source: [SRC-26#p16, SRC-24#p19, SRC-15#p21]
hash: 4d8988684075
pins: [definition@0.11.2, design@0.16.15]
---

E1: Swatch groups "Wood", "Metal", "Translucent", "Glowing" | the built-in appearances | such as "Walnut", "Maple", "PETG translucent"; a swatch and a name each
E2: "Applies to" line | the selection | such as "Top and 4 aprons"
E3: Grain arrow on the selected board | the part's grain direction | drag an end to turn it; snaps to the board's edges
E4: "Brightness" and "Colour" fields | a glowing appearance | shown only for "Glowing"
S1: state nothing selected: → "Select one or more bodies to change how they look"
S2: state mixed selection: the bodies have different looks → "Mixed"; choosing a swatch sets all of them
S3: state print colours showing: → "You're seeing print colours" with "Show materials"
I1: entry: "Appearance" on the toolbar, or a body's right-click menu
I2: a click on a swatch applies it at once; it can be undone
A1: swatches are a grid moved through with the arrow keys; each is announced by its name
