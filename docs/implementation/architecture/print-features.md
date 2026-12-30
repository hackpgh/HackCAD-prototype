---
title: Snap fits, living hinges, springs and diffusers
---

# Snap fits, living hinges, springs and diffusers

How the print features of the Print features tool are built, as the code on `main` is built (#136, #137). It implements R-FEAT-030
(snap fits), R-FEAT-031 (living hinges), R-FEAT-032 (zigzag springs) and R-FEAT-033 (diffusers) on the screen SCR-MODEL-15. The
first three are one step between two bodies; the project keeps the sizes and which printer gaps they follow, so a hook, a strip or a
spring follows its bodies and the printer. A diffuser is a body of its own made from one edge of an opening, and follows the
opening.

## From a click to a step

```mermaid
flowchart TD
  tool["Print features<br/><small>toolbar of 3D print, command search</small>"] --> mode["PrintFeatureMode<br/><small>a ModelOperationMode</small>"]
  pick["Two clicks on bodies<br/><small>or two bodies selected first</small>"] --> mode
  edge["A click on an edge, for a diffuser<br/><small>edge_pick.h, view edge_pick</small>"] --> mode
  mode -->|"view print_feature_sizes"| sizes["flex_commands read_sizes<br/><small>nozzle, slip fit, print-in-place gap of the printer</small>"]
  mode --> panel["PrintFeaturePanel<br/><small>Make, bodies, sizes, Clearance and Test fit, why line</small>"]
  panel -->|"OK"| add["add_snap_fit · add_living_hinge · add_spring · add_diffuser"]
  panel -->|"Test fit"| fit["Fit tool (SCR-MODEL-09)<br/><small>on the first body</small>"]
  add --> doc["core::Document"]
  doc --> worker["eval::Worker<br/><small>model_snaps.cpp, model_flexures.cpp, model_openings.cpp</small>"]
```

The tool takes the bodies selected when it starts, or the next two clicks; the hint bar asks for the first body, then says "Now
click the body it moves against". The panel's Make choice picks Snap fit, Living hinge, Spring or Diffuser, and the panel shows the
rows of that kind. A diffuser takes an edge instead: a click on an edge round the opening (the hint bar asks for it), or an edge
selected when the tool starts, which puts the tool on Diffuser; the row names the body ("Edge of Front shell") and its cross clears
it. Suggested values come from the printer through the view `print_feature_sizes`, each with a why line ("0.2 mm: slip fit
for this printer", "0.4 mm: print-in-place gap for this printer"); without a printer the line says it is built in and offers Choose
a printer. While the values are typed the step is previewed; a failure shows in red with the step's message, as for every step.

| Kind | Rows | Defaults and where they come from |
|---|---|---|
| Snap fit | Body with hook, Body with catch, Number, Width, Thickness, Overlap, Clearance and Test fit | 2 hooks, 8 mm wide, 1.6 mm thick, 0.8 mm overlap, strain 2 % (R-FEAT-030, assumed); clearance `printer.slip` |
| Living hinge | Body 1, Body 2, Thickness, Gap (measured), a note on materials | 0.5 mm thick (R-FEAT-031, assumed); the gap is the space between the bodies |
| Spring | Moving body, Fixed body, Type, Turns, Travel, Pressed, Show, Clearance and Test fit | strip two nozzle widths, 10 mm wide (R-FEAT-032, assumed); clearance `printer.hinge`; 4 turns and 10 mm of travel are the panel's own starting values, which the documents do not give |
| Diffuser | Opening edge, Thickness, Inset, Material | 1.2 mm thick, 0.2 mm inset (R-FEAT-033 C5), material "Translucent white" (C3), which can be typed over; no Clearance row and no why line, as nothing comes from the printer |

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

A diffuser is a body of its own, named Diffuser, with the material of the step (the body's `material` in the model's report). It is
made from its body with the opening as that body was just before the diffuser in the history (`edgeAfter`), so a later step of that
body does not move it, and a change to the opening does. `kernel::filled_opening()` finds the face the edge bounds on the outside and
the loop of edges round the opening, shrinks that loop by the inset on the surface, and thickens the patch of the face inside it
inwards by the thickness; a curved face gives a curved diffuser. The thick solid from OCCT's `MakeThickSolidBySimple` can come out
inside out, so it is turned the right way with `BRepLib::OrientClosedSolid` before anything else uses it. An edge that runs round
no opening of a face (an outer edge) fails with `not_closed_opening`, "Pick the edge of a closed opening."; an opening narrower than
twice the inset fails with `nothing_left`.

| File in `src/core/` | What it does |
|---|---|
| `features/flex_commands.cpp` | The module `flex`: `add_`/`edit_snap_fit`, `add_`/`edit_living_hinge`, `add_`/`edit_spring` through the shared step commands, refusing a wrong direction or shown value and a spring without travel; the view `print_feature_sizes` |
| `eval/model_flex.h` | The steps' entry points, what `plan_of()` takes from their features, and the lasting names of their faces |
| `eval/model_snaps.cpp` | Hooks spread evenly on the two long walls of the catch body, each with an arm long enough for the strain (1.5 · thickness · overlap ÷ length²), a barb and a 30° ramp; catches a clearance larger except at the holding face |
| `eval/model_flexures.cpp` | The hinge strip on the bed across the gap, rounded into both bodies; refused below the nozzle ("Thinnest this printer can make is 0.4 mm.") or with a gap under 3.2 × thickness. The spring's 2 · turns bars between the bodies, refused with the missing length when there is no room; shown compressed, the moving body moves by the travel the pressed way |
| `features/flex_commands.cpp` (diffuser) | `add_diffuser` and `edit_diffuser`: an `edge` as the edge tools name it, `thickness`, `inset` and `material` |
| `eval/model_openings.cpp` | `read_diffuser()`, `place_diffuser()` and `diffuser()`: the body with the opening as it was before the step, the defaults of R-FEAT-033 C3 and C5, a body of its own named Diffuser; its faces are named `outside`, `inside`, `side<n>` and `wall<n>` |
| `kernel/openings.h`, `kernel/openings.cpp` | `filled_opening()`: the patch of the outer face inside the opening, smaller by the inset, made thick inwards and turned outwards |
| `eval/steps.cpp`, `modules.cpp` | The four steps in the registry and the module in the list |
| `eval/plan.cpp` | `plan_of()` for one body, as a preview asks for it, also keeps the bodies whose state after a step it takes (`Step::after`), so that the ghost of a diffuser or of a lip between two bodies can be built |

## In the shell

| File in `src/shell/` | What it does |
|---|---|
| `print_feature_mode.h` | `PrintFeatureMode`: the tool `print_features`. Keeps the two bodies, or for a diffuser the edge named by the core (`pickEdge()`, through `edge_pick::ask`), measures the hinge gap from their bounds, reads the sizes, sends the add command and opens the Fit tool for Test fit. Listed once in `buildModes()` |
| `print_feature_panel.h` | `PrintFeaturePanel`: the Make choice and one box of rows per kind (E1 to E4), the shared Clearance row with Test fit (E6) and the why line (E5) |
| `tool_words.cpp`, `pictures_tools.cpp` | The words and the picture of `print_features` |

## Tests

| Test | What it holds |
|---|---|
| `tests/core/flex_test.cpp` | Hooks and catches with their clearance and strain, an overlap that does not fit (R-FEAT-030); the strip, a thin strip and a small gap (R-FEAT-031); the spring's free length, its clearance, one body, no room and compressed (R-FEAT-032) |
| `tests/core/diffuser_test.cpp` | The window of a flat plate filled, 1.2 mm thick and 0.2 mm in, following the window made wider; a round opening through a rounded corner; an outer edge and a slot too narrow refused (R-FEAT-033 TC-1, TC-2) |
| `tests/shell/viewport_print_features_test.cpp` | The tool in the window: the spring compressed, no room, one body picked and Test fit, a thin hinge, a snap fit on a box and lid, one Undo taking back the whole step of each kind (R-FEAT-030 C6); a diffuser in a clicked window, and an outer edge in red (SCR-MODEL-15 E4, S4) |
| `tests/shell/screens/model_print_features.cpp` | The screen SCR-MODEL-15 in the states spring, `snap`, `hinge` and `diffuser` ([Screens and mockups](screens.md)) |
| `tests/core/examples/flex.h`, `tests/core/walks/flex.h` | The commands of the module in the examples and the walk of the schema test |
| `tests/naming/names_test.cpp`, `tests/naming/gaps.txt` | Every face of a diffuser of a round window named (R-HIST-004 TC-5); the corpus does not yet resize, divide, merge, draw again, reorder or suppress a diffuser |

## Known limits

- A diffuser is made from one edge of the opening; the oval window of R-FEAT-033 TC-1 is tested as a rectangle rounded to half its height, and the curved case as a round opening through a rounded corner. No diffuser has been printed yet.
- Hooks and springs cannot be dragged along the edge in the viewport (SCR-MODEL-15 I2); hooks are spread evenly.
- The strain limit is a value of the step; a material profile does not set it yet.
- How strongly a spring pushes is not calculated. The PETG print of the toaster's lever spring (R-FEAT-032 TC-M1) has not been made.

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-22 | The page: snap fits, living hinges and springs (#136) |
| 2 | 2026-12-22 | Diffusers (#137) |
| 3 | 2026-12-30 | Refactor (#407): the picture tables are in files of their own by area |
