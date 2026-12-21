---
title: Fits and sockets
---

# Fits and sockets

How named fits, sockets and test fits work in the window and in the core, as the code on `main` is built (#45). It implements
R-FEAT-023 (size an opening from the part that goes in and a named fit), R-FEAT-024 (a socket shaped like the part) and R-FEAT-025
(test pieces and saving the gap that fitted) on the screens SCR-MODEL-09 (the Fit tool) and SCR-MODEL-05 E7 (Part it holds in
Extrude). The project keeps the name of the fit and the part that goes in, never the resulting number, so every opening follows the
part, the printer and the gap.

## From a click to a step

```mermaid
flowchart TD
  fit["Fit<br/><small>toolbar of 3D print, command search: socket, test fit</small>"] --> mode["FitMode<br/><small>a ModelOperationMode</small>"]
  pick["Click on the part that goes in<br/><small>a body, or a face of it</small>"] --> mode
  mode -->|"view fit"| view["fit_commands read_fit<br/><small>size, gap and its source, sum, uses, test sizes</small>"]
  mode --> panel["FitPanel<br/><small>part, fit, result, gap section, source, Which one fitted?</small>"]
  panel -->|"Test fit (OK)"| test["add_fit_test<br/><small>a new part Test fit · Slip with five fit_piece steps</small>"]
  panel -->|"a gap button"| save["save_fit<br/><small>the project's printer, marked with the date</small>"]
  extrude["Extrude on one flat face<br/><small>Part it holds, Fit; Distance reads Depth</small>"] -->|"OK"| socket["add_socket"]
  hole["add_hole with fit and holds"] --> doc
  test --> doc["core::Document"]
  save --> doc
  socket --> doc
  doc --> worker["eval::Worker<br/><small>model_fits.cpp, model_holes.cpp</small>"]
```

The Fit tool takes the body selected when it starts, or the body of the next click. The panel shows the part's size ("Ø8", or
"40 × 20" for a part that is not round), the fit in a drop-down with its feel, the value under it ("printer.slip = 0.2", or
"built-in slip = 0.2"), the result as a sum ("Ø8 + 0.2 per side = Ø8.4"; a press fit subtracts), and where the value comes from.
The gap section is a toggle in the panel and opens by itself when the fit changes; it is drawn at a round scale that makes the gap
at least 20 px wide and says the gap and the scale as text. Test fit is the panel's OK: it adds the test pieces and ends the tool.
Opened again, the panel offers the five gaps of the last test pieces of that fit as buttons; the one picked is saved, every use is
rebuilt, and the hint bar says "Saved 0.25 mm · 6 places updated".

A socket is made in Extrude: with exactly one flat face picked the panel shows Part it holds (None, or a body of the project); when a
body is chosen a Fit row appears and Distance reads Depth, and OK sends `add_socket` instead of an extrude.

## Where a gap comes from

`features::gap_of()` looks in order at the material of the part (its stock), at the project's machine in a machining project that
has one, at the project's printer, and else uses the built-in gap (clearance 0.25, running 0.22, slip 0.2, press 0.05 mm per side).
Without a printer the source reads "Built-in default · Choose a printer". A saved test fit writes the value to the project's copy of
the printer (or machine; a project without a printer gets one named "This project") and marks it in its `testFit` with the date,
so the source line reads "From MK4 · tested 2026-12-20".

## In the shell

| File in `src/shell/` | What it does |
|---|---|
| `fit_mode.h` | `FitMode`: the tool `fits`. Keeps the body that goes in, reads the view `fit` again after each rebuild, takes the test sizes from the `fit_piece` steps of that body and fit (else the five around the gap), saves a picked gap with `save_fit` and says how many places were updated. Listed once in `buildModes()` (`workspace_modes.cpp`) |
| `fit_panel.h` | `FitPanel`: part (E1), fit and value (E2), result (E3), the toggle and the `GapSection` (E4), Test fit as the OK (E5), Which one fitted? (E6) and the source line (E7); `GapSection` draws part, wall and gap at a round scale |
| `extrude_panel.h`, `extrude_mode.cpp` | Part it holds and Fit (SCR-MODEL-05 E7) for one picked face; `ExtrudeMode::command()` sends `add_socket` when a part is held |
| `tool_words.cpp` | The words of `fits`: fit, socket, test fit |

## In the core

| File in `src/core/` | What it does |
|---|---|
| `features/fits.h` | The four fits, their feel and gap names, `gap_of()`, `fitted()`, `round_size()` and the sum as text |
| `features/fit_commands.cpp` | The module `fits`: `add_socket`, `edit_socket`, `add_fit_test` (a new part "Test fit · Slip" with five `fit_piece` steps, gaps 0.05 mm apart, the order reversed for press), `save_fit`, `set_machine`, and the view `fit` |
| `features/command_params.h` | `param()` and `text_of()`, the two readers of a setting of a feature that the commands of fits, shells, splits, edge profiles and revolve, sweep and loft all use (A-API-1) |
| `eval/model_fits.cpp` | `socket`: the outline of the held part where it crosses the face, grown by the gap, cut to the depth; inner holes left out unless `keepHoles`; reliefs in the inner corners for a milled part (a circle of the tool's radius 0.01 mm past the corner); refused with "The part does not reach this face." or with the place of a wall under 0.4 mm. `fit_piece`: a ring 5 mm high with a 3 mm wall, or a frame with a 5 mm wall, and a tab with the gap engraved |
| `eval/model_holes.cpp` | A hole of custom size with `fit` and `holds` takes its diameter from the held part and the fit |
| `eval/plan.cpp` | `put_before()` and `onto_body_after_uses()`: a body that a socket or a fitted hole uses is computed before the body it is cut into |
| `model.h`, `model.cpp` | `Model::machine`, written to and read from the file like the printer; the `testFit` marks of a printer stay in it |

## Tests

| Test | What it holds |
|---|---|
| `tests/core/fit_test.cpp` | Openings for each fit (R-FEAT-023 TC-1), uses that follow the part and the printer and a file without the number (TC-2), the machine's and the material's gap and the built-in default (TC-3); the rail socket (R-FEAT-024 TC-1), kept holes, the socket following the part (TC-2), milled reliefs, a thin wall and a part that stops short (TC-3); five press pieces (R-FEAT-025 TC-2) and a saved gap that updates six uses (TC-3) |
| `tests/shell/viewport_fit_test.cpp` | The tool in the window: the pin, its fit and the gap section; Test fit and the gap that fitted; a face made a socket through Extrude; also at 200 % |
| `tests/shell/screens/model_fit.cpp`, `model_extrude.cpp` | The screen SCR-MODEL-09, and SCR-MODEL-05 in the state `socket` ([Screens and mockups](screens.md)) |
| `tests/core/examples/fits.h`, `tests/core/walks/fits.h` | The commands of the module in the examples and the walk of the schema test |
| `tests/naming/names_test.cpp` | The parts `socket` and `fit_piece` for lasting names; `gaps.txt` lists their edits not in the corpus |

## Known limits

- No "Save for this project only" for a shared printer profile (R-FEAT-025 C5, TC-4, SCR-MODEL-09 S3): the gap is saved to the project's copy of the printer, never to a profile in the library.
- The Fit tool is reached from the toolbar and command search and through Extrude's Part it holds; holes and inserted parts have no Fit menu yet (SCR-MODEL-09 I1); [Edge profile](edge-profiles.md) has a Fit row of its own (SCR-MODEL-12 E4).
- The gap section is a drawing of part, wall and gap, not a cut through the model.
- The pieces of a test fit are not opened for printing; they are a part of the project to export.

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-20 | The page: named fits, sockets, test fits (#45) |
| 2 | 2026-12-20 | Known limits: Edge profile has its Fit row (#47) |
