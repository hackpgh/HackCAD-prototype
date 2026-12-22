---
title: Snap fits, living hinges and springs
---

# Snap fits, living hinges and springs

How the print features that bend are built, as the code on `main` is built (#136). It implements R-FEAT-030 (snap fits),
R-FEAT-031 (living hinges) and R-FEAT-032 (zigzag springs) on the screen SCR-MODEL-15. Each is one step between two bodies; the
project keeps the sizes and which printer gaps they follow, so a hook, a strip or a spring follows its bodies and the printer.

## From a click to a step

```mermaid
flowchart TD
  tool["Print features<br/><small>toolbar of 3D print, command search</small>"] --> mode["PrintFeatureMode<br/><small>a ModelOperationMode</small>"]
  pick["Two clicks on bodies<br/><small>or two bodies selected first</small>"] --> mode
  mode -->|"view print_feature_sizes"| sizes["flex_commands read_sizes<br/><small>nozzle, slip fit, print-in-place gap of the printer</small>"]
  mode --> panel["PrintFeaturePanel<br/><small>Make, bodies, sizes, Clearance and Test fit, why line</small>"]
  panel -->|"OK"| add["add_snap_fit · add_living_hinge · add_spring"]
  panel -->|"Test fit"| fit["Fit tool (SCR-MODEL-09)<br/><small>on the first body</small>"]
  add --> doc["core::Document"]
  doc --> worker["eval::Worker<br/><small>model_snaps.cpp, model_flexures.cpp</small>"]
```

The tool takes the bodies selected when it starts, or the next two clicks; the hint bar asks for the first body, then says "Now
click the body it moves against". The panel's Make choice picks Snap fit, Living hinge or Spring, and the panel shows the rows of
that kind. Suggested values come from the printer through the view `print_feature_sizes`, each with a why line ("0.2 mm: slip fit
for this printer", "0.4 mm: print-in-place gap for this printer"); without a printer the line says it is built in and offers Choose
a printer. While the values are typed the step is previewed; a failure shows in red with the step's message, as for every step.

| Kind | Rows | Defaults and where they come from |
|---|---|---|
| Snap fit | Body with hook, Body with catch, Number, Width, Thickness, Overlap, Clearance and Test fit | 2 hooks, 8 mm wide, 1.6 mm thick, 0.8 mm overlap, strain 2 % (R-FEAT-030, assumed); clearance `printer.slip` |
| Living hinge | Body 1, Body 2, Thickness, Gap (measured), a note on materials | 0.5 mm thick (R-FEAT-031, assumed); the gap is the space between the bodies |
| Spring | Moving body, Fixed body, Type, Turns, Travel, Pressed, Show, Clearance and Test fit | strip two nozzle widths, 10 mm wide (R-FEAT-032, assumed); clearance `printer.hinge`; 4 turns and 10 mm of travel are the panel's own starting values, which the documents do not give |

## In the core

A snap fit stands on two bodies: its step id is on both, the hooks are added to one and the catches cut into the other. Both
halves are laid out from the body with the catches as it was before the step, so neither waits for the other in the plan. When the
arm cannot be long enough for the overlap, the catch half fails with the overlap that would fit, and the hook half waits for it;
`preview.cpp` shows the other half's message for a step on two bodies. A living hinge and a spring join the second body into the
first, as a combine does, so the result prints in one piece.

A spring is shown released or compressed, as the step's `shown` value says (released by default): compressed, the moving body is moved by
the travel in the direction pressed (`-z`, down, by default; `direction_of()` reads the text), and the bars and the room they need are
measured on that. A spring without room for its turns and travel fails with the missing length ("The spring needs … mm more room for this
travel."), and a hinge strip under the nozzle or a gap too small to fold fails as well; in the window each is a red ghost with that reason,
and nothing is added (R-FEAT-031 C6, R-FEAT-032 C6 and C7).

| File in `src/core/` | What it does |
|---|---|
| `features/flex_commands.cpp` | The module `flex`: `add_`/`edit_snap_fit`, `add_`/`edit_living_hinge`, `add_`/`edit_spring` through the shared step commands, refusing a wrong direction or shown value and a spring without travel; the view `print_feature_sizes` |
| `eval/model_flex.h` | The steps' entry points, what `plan_of()` takes from their features, and the lasting names of their faces |
| `eval/model_snaps.cpp` | Hooks spread evenly on the two long walls of the catch body, each with an arm long enough for the strain (1.5 · thickness · overlap ÷ length²), a barb and a 30° ramp; catches a clearance larger except at the holding face |
| `eval/model_flexures.cpp` | The hinge strip on the bed across the gap, rounded into both bodies; refused below the nozzle ("Thinnest this printer can make is 0.4 mm.") or with a gap under 3.2 × thickness. The spring's 2 · turns bars between the bodies, refused with the missing length when there is no room; shown compressed, the moving body moves by the travel the pressed way |
| `eval/steps.cpp`, `modules.cpp` | The three steps in the registry and the module in the list |

## In the shell

| File in `src/shell/` | What it does |
|---|---|
| `print_feature_mode.h` | `PrintFeatureMode`: the tool `print_features`. Keeps the two bodies, measures the hinge gap from their bounds, reads the sizes, sends the add command and opens the Fit tool for Test fit. Listed once in `buildModes()` |
| `print_feature_panel.h` | `PrintFeaturePanel`: the Make choice and one box of rows per kind (E1 to E3), the shared Clearance row with Test fit (E6) and the why line (E5) |
| `tool_words.cpp`, `pictures.cpp` | The words and the picture of `print_features` |

## Tests

| Test | What it holds |
|---|---|
| `tests/core/flex_test.cpp` | Hooks and catches with their clearance and strain, an overlap that does not fit (R-FEAT-030); the strip, a thin strip and a small gap (R-FEAT-031); the spring's free length, its clearance, one body, no room and compressed (R-FEAT-032) |
| `tests/shell/viewport_print_features_test.cpp` | The tool in the window: the spring compressed, no room, one body picked and Test fit, a thin hinge, a snap fit on a box and lid, one Undo taking back the whole step of each kind (R-FEAT-030 C6) |
| `tests/shell/screens/model_print_features.cpp` | The screen SCR-MODEL-15 in the states spring, `snap` and `hinge` ([Screens and mockups](screens.md)) |
| `tests/core/examples/flex.h`, `tests/core/walks/flex.h` | The commands of the module in the examples and the walk of the schema test |

## Known limits

- The diffuser (SCR-MODEL-15 E4, S4) is not built.
- Hooks and springs cannot be dragged along the edge in the viewport (SCR-MODEL-15 I2); hooks are spread evenly.
- The strain limit is a value of the step; a material profile does not set it yet.
- How strongly a spring pushes is not calculated. The PETG print of the toaster's lever spring (R-FEAT-032 TC-M1) has not been made.

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-22 | The page: snap fits, living hinges and springs (#136) |
