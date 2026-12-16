---
title: "Parameters"
---
# Parameters (named values)

A parameter is a named number you can use anywhere you'd type a number. Set `wall = 2` once, use `wall` in ten places, and changing it to 2.4 changes all ten.

![The Parameters panel and where named values appear](img/parameters.jpg)

## Making one

| Way | How | Best for |
|---|---|---|
| From scratch | Parameters on the toolbar ▸ + Add, type a name and value | Planning the main sizes before you draw |
| From a value you typed | Type `=r_corner` in any field instead of a number. Press Enter: if the name is new, HackCAD asks for its value and creates it | Naming as you go |
| From an existing dimension | Right-click a dimension ▸ Make parameter | Something you notice you'll reuse |
| Promote a value | Select several dimensions with the same value ▸ Use one parameter | Tidying up after the fact |

## Using one

- Type the name in any number field: a sketch dimension, an extrude distance, a fillet radius, a pattern count. Autocomplete lists the parameters as you type, with their values.
- Write a formula: `travel + 100`, `width / 2`, `r_corner * 2`, `wall + fit_slip`. Units follow the project; add one to mix: `3 in + 5 mm`.
- A dimension driven by a parameter shows in purple with the name: `r_corner = 6`. Hover to see where else it's used.
- Change the value in the Parameters panel, or double-click any purple dimension and edit it there. Either way, every use updates.

## Scopes

| Scope | Lives in | Example | Notes |
|---|---|---|---|
| Project | Project | travel, wall, r_corner | The default. Shown at the top of the Parameters panel |
| Part | One body | boss_h in the back shell | Same name can mean different values in different parts |
| Printer | Your printer profile | printer.slip, printer.press, printer.nozzle | Read-only here; change them in the printer profile |
| Material | Your stock or filament | stock.thickness for 3/4 in plywood (0.71 in actual) | Set by the library stock you choose |
| Library part | A part's own settings | rail.length, gear.teeth | Exposed fields you can set from a project parameter |

## Rules that keep it simple

- Names use letters, numbers and `_`, and start with a letter. HackCAD suggests one from the dimension's label: "Corner radius" becomes `corner_radius`.
- A circular reference (`a = b + 1`, `b = a - 1`) is refused with the loop named, before anything breaks.
- Deleting a parameter that's in use asks whether to replace it with its value or with another parameter.
- Parameters export with the project and can be copied to another project as a set (for example, a "Gridfinity" set with `grid = 42` and `height_unit = 7`).
