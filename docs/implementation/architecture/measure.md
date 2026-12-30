---
title: Measure
---

# Measure

How HackCAD reads sizes from the model without changing it: the size of one picked corner, edge or face, and the distance or angle between two.
It realizes part of A-KERN-1, A-API-1, A-UI-1 and A-REND-1, implements R-VIEW-011 and R-VIEW-012, and builds SCR-SHELL-10 (since #144).
How the view finds what is under the pointer is on [3D view](viewport.md); the tools and their keys are on [Window and projects](window.md).

## From a click to a value

```mermaid
flowchart TD
  key["Shift+M, the toolbar, View ▸ Measure<br/>or command search"] --> mode["MeasureMode<br/><small>a mode and the top view layer</small>"]
  click["A click in the 3D view"] --> mode
  mode -->|"scene pick: corner, edge or face"| picks["Two pick places<br/><small>the next click fills the first empty one</small>"]
  picks -->|"hc_query measure"| view["read_measure()<br/><small>finds the shape of each body</small>"]
  view --> kernel["size_of(), between()<br/><small>exact shape, not the mesh</small>"]
  kernel --> answer["picks, between, or gone"]
  answer --> panel["MeasurePanel<br/><small>SCR-SHELL-10</small>"]
  answer --> line["grey line and label<br/><small>in front of the model</small>"]
```

Measuring is a query, so it adds nothing to the history, does not mark the project changed and is never saved (R-VIEW-011 C8, R-VIEW-012 C8). A script gets the same values from the same view.

| File | What it does |
|---|---|
| `src/core/kernel/measure.h`, `measure.cpp` | `size_of()`: the length of an edge, the radius, diameter and centre of a circle or a cylinder or sphere, the area of a face, the place of a corner. `between()`: the smallest distance and its two nearest points, the difference along X, Y and Z, the distance between centres or parallel axes, the angle (0° to 90°) and its other side, and whether two bodies touch or overlap. Directions within 0.001° are parallel. Bodies are measured where they are placed. |
| `src/core/measure_views.h`, `.cpp` | The view `measure` (`{"picks":[{body, kind, number, name, at}]}`). A corner is found by where it is (`at`), as the view numbers corners its own way; edges and faces by number, or by their stable name, which wins. A pick whose geometry is gone answers `{"gone":{"pick", "kind"}, "problem":"The picked edge is gone."}` and no value. |
| `src/shell/measure_mode.h`, `.cpp` | `MeasureMode`: the tool `measure`, kept free so that it also starts in an open sketch (`ToolRegister::keepFree`). It takes clicks before everything else (`Rank::Measure`), asks the view again after every rebuild and change of units, draws the line and its label, and announces each value to screen readers. |
| `src/shell/measure_panel.h`, `.cpp` | `MeasurePanel`: the picks with a clear button each, the main value, the values that apply with a Copy button each, Clear and Done. Values use the project's units and decimals; Copy puts the value with its unit on the clipboard. |
| `src/shell/render_image.h` | `valuePicture()`: the label of a value, shared with the arrow of Extrude. |

## Picks and keys

- A click fills the first empty pick; a click on a picked thing takes it away; a click after two picks starts a new measurement with it.
- Esc clears the picks, and a second Esc closes the tool. In a narrow window, where the panel covers the view, the first Esc closes the panel, as everywhere in the window. The panel comes over the view with the first pick, and again when the window becomes narrow while something is picked, as with the operation panels (`ModelOperationMode`); its values scroll when the window is low (`operation_panel::addScrolled`), with Clear and Done at the bottom.
- Shift+M starts Measure outside a sketch. Inside a sketch Shift+M is Midpoint (UXR-SHELL-003 C2): the tool register takes the key off a kept-free tool while the tools are held, and Measure starts there from the toolbar, the menu or search. The open sketch and a half-drawn line are as they were when Measure closes.
- Two picks on the same body are "apart"; touching and overlapping are said only between different bodies.

## Not built yet

- Sketch curves as picks (R-VIEW-011 C1): only corners, edges and faces of bodies.
- An arc for an angle (R-VIEW-012 C6): the angle is shown in the panel; the line is drawn only for distances.
- The toolbar of [Assembly](assembly.md) has no Measure button; measuring placed parts there (R-VIEW-012 C1) has not been tried.
- The 100 ms limit on the hardware floor (R-VIEW-012 C9, TC-5) is not measured.

## Tests

`measure_test` (the kernel, R-VIEW-011 TC-1 to TC-4), `measure_view_test` (the view and TC-5), `viewport_measure_test` (R-VIEW-012 TC-1 to TC-4 and SCR-SHELL-10 S1 to S5, also at 200 %). `screens_test` opens the panel with two corners picked (`tests/shell/screens/shell_measure.cpp`) and checks E1 to E4 and E6 against the design; E5, the line in the view, is no control and is left to `viewport_measure_test`.

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-30 | The Assembly workspace exists (audit, #402) |
