# HackCAD Specification — agent primer

Read this first. Then load only what the task needs; never read `docs/` for facts (it is generated).

**What it governs.** What the HackCAD software must do and how it is divided: the components (`A-`), the document's
data (`M-`), the technical decisions (`ADR-`) and the testable requirements per area (`R-`). It realizes the definition's
features (`F-`) and the design's screens (`SCR-`, `DLG-`). Code and tests follow it; where the code has to differ, the
specification is corrected in the same change. Version: `specification/VERSION`.

**The shape of the system.** One C++20 core (`hackcad_core`, no Qt) behind a C interface (A-API-1); one WebGPU
renderer (A-REND-1); one Qt shell (A-UI-1). Dependencies point one way: shell → renderer → C interface → modules
(CAM, electronics, motion, assembly, wood, print, drawing, exchange, library) → evaluator → document, naming,
solver, parameters → file, profiles, kernel adapter. No element uses one to its left, and `U` clauses have no cycles.

**Where things are**

| Path | Holds | Normative? |
|---|---|---|
| `specification/requirements/R-<AREA>-<nnn>/requirement.md` | the requirement as numbered clauses | yes |
| `…/prose.md` | the same requirement written for readers, with its rationale; the only part the site shows | no — explains |
| `…/TC-<n>.md`, `…/TC-M<n>.md` | automated and manual test cases; `verifies:` names the clauses | yes |
| `…/base.md`, `…/CR-<n>.md` | first released state, then each change as clause operations | history |
| `specification/architecture/A-*` | elements: `P` provides · `U` uses · `K` constraint | yes |
| `specification/model/M-*` | entities: `F` field · `R` relation · `I` invariant | yes |
| `specification/decisions/ADR-*` | decisions: `D` decision · `O` rejected option · `C` consequence | yes |
| `specification/narrative/` | reader pages; `<!-- slot: x -->` marks where items are inserted | no |
| `specification/changes/<version>.md` | one change set per version | history |
| `specification/primer/map.md` | one line per item: id, kind, status, version, page, title (generated) | index |

**How to read cheaply**

1. Find: `vio-docs locate "<words>"`, or `grep` the map for a word in titles.
2. Read one item: `vio-docs show <ID>` (clauses only). Add `--prose` only when the reason matters, `--tests` for its
   test cases, `--history` for its changes. `vio-docs lens <ID>` adds everything it stands on.
3. What changed: `vio-docs changes <from> <to>` — net clause operations per item.
4. Cite a clause as `R-SKT-001.C3`. Labels are permanent: C3 always means the same clause, even after edits.

**To build a requirement:** read it with its tests, the elements in `constrained_by` (their `K` clauses bind you), the
entities it touches, and the screens in `design`. Write the tests first: GoogleTest for the core, Qt Test for the
shell; `TC-M<n>` is a check a person does. Numbers marked "assumed" in the prose are ours, not the sources'.

**Areas** — as in `definition/areas.md`. R-APP-901 and up are about the build, tests, speed and releases.

Conventions for writing: `specification/primer/conventions.md`.
