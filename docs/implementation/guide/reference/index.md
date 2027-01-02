---
title: "Reference guide"
---
# Reference guide: tools, constraints and parameters

*Dec 7, 2026 · Brian Bogovich*

!!! info "Written during UX design"
    This guide was written during UX design, before the app existed. It describes the intended behaviour of HackCAD, and screens may differ from the finished app.

[Original reference guide (PDF)](https://github.com/hackpgh/HackCAD-prototype/blob/main/designdocs/HackCAD%20Reference%20Guide%20Tools%2C%20Constraints%20and%20Parameters.pdf){ target=_blank }

## How to use this guide

This guide lists every HackCAD tool and idea on one or two lines each: what you set, and what happens. Each section has a figure; look for your tool there first, then read its row.

The two worked examples (corner radii and a bracket angle) show the parts members find hardest: constraints and named values.

## Pages in this reference

- [Parameters](parameters.md): named values, how to make and use them, and their scopes.
- [Constraints and dimensions](constraints-and-dimensions.md): how HackCAD shows rules, geometric constraints, dimensions and dimension styles.
- [Worked examples](worked-examples.md): corner radii, a bracket with a set bend angle, and bending flat parts.
- [Sketch tools](sketch-tools.md): the sketch toolbar and the tools that come with a tool set.
- [History and reusing sketches](history-and-sketches.md): the History bar and the Sketches panel.
- [Features and modifiers](features-and-modifiers.md): tools that make and change solid shape, and fits.
- [Assembly, motion and output](assembly-and-output.md): joints, links, checks, outputs, process chips, workspaces and tool sets.
- [Helpers and checks: modelling and shop](helpers-modelling.md)
- [Helpers and checks: assembly and electronics](helpers-assembly-electronics.md)
- [Helpers and checks: printing and library](helpers-print-library.md)

## The model in four layers

| Layer | What it is | Where you see it |
|---|---|---|
| Sketch | Flat lines, arcs and circles on a face or plane, held in place by constraints and dimensions | Sketch toolbar; History bar |
| Feature | A step that makes or changes 3D shape from a sketch or an edge: extrude, fillet, shell | Model toolbar; History bar |
| Body | One solid part with its own process chip: print, cut, CNC or bought | Model tree |
| Assembly | Bodies placed together, with joints that say how they move | Assembly tab |

Every number in every layer can be a parameter: a named value like `wall` or `r_corner` that you set once for the project.

## Colour language

| Colour | Means | Example |
|---|---|---|
| Black line | Fully defined: it can't move unless you change a number | A rectangle with width, height and position set |
| Blue line | Still free: drag it and it moves | A rectangle with no position yet |
| Grey value in brackets | Reference: shown for information, doesn't drive anything | (42.5) |
| Purple value | Comes from a parameter | r_corner = 6 |
| Red | Conflict: two rules disagree | A width set twice to different numbers |
| Orange circle | Tutorial callout: what to click (not part of the app) | — |
| Violet dashed line, REF | Reference overlay: line up with it or constrain to it, but it isn't part of your sketch (purple text is still a parameter value) | The case's screen window shown on the board sketch |
| Amber banner | You are editing an earlier step of the history | Editing step 3 of 9 · Sketch 1 |
| Orange fill in a history picture | What that step changed | The opening Shell 1 removed |
| Blue dashed outline, "free" | A part with no position yet; auto layout may move it | The battery before you place it |

Pictures are on when you start in guided mode. If they are off: click **Show tool pictures** at the right end of the toolbar. Every tool then shows a small before/after picture and a few words ("Fillet · Round an edge"). These are the same pictures used in this guide. Click **Hide tool pictures** for compact buttons; hovering a button for a moment still shows its picture.

While guided mode is on, a tool with several steps lists them at the top of the right panel. Done steps get a check mark and the next one is bold. Do them in any order; nothing waits for the list. Once you have used a tool six times its list goes away, or becomes one line for a long tool; click the line to see all steps.

Click an idler end, or the slot in it, to read how to set the belt, with a button for the **Twang test**: pluck the belt and listen. Insert or click the V-wheel kit with the eccentric spacer to see how turning the spacer brings the wheel to the rail.

![The compact toolbar with a hover picture, and the expanded toolbar with a picture on every tool](img/toolbar-pictures.jpg)
