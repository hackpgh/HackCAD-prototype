---
title: Sketch solver
---

# Sketch solver

How a sketch is solved, what is still free in it, and how a point is dragged. It realizes A-SOLV-1 and implements
R-SKT-001, R-SKT-002, R-SKT-003 and R-SKT-004. The commands that use it are on
[Document store and C interface](document.md); where PlaneGCS comes from is on [Build and libraries](build.md).

The solver is reached through the commands that [draw](sketch-drawing.md), [change](sketch-editing.md), [add rules](sketch-rules.md) and drag, and the tests.

## Files

| File | What it does |
|---|---|
| `src/core/sketch/sketch.h`, `sketch.cpp` | A sketch as plain values: points, lines, circles, arcs, ellipses and splines, constraints and dimensions, reference and construction geometry. Reads and writes the `params` of a `sketch` feature, and `problem()` refuses what cannot be solved before PlaneGCS sees it. |
| `src/core/sketch/solver.h`, `solver.cpp` | `solve()`, `analyse()` and `Drag`. PlaneGCS types stay in this file and the `gcs_*` files, and Eigen in those, `freedom`, `missing` and `steps` (A-SOLV-1 K4). |
| `src/core/sketch/sketch_json.cpp` | A sketch as JSON, and back: the form in the saved file and in the views |
| `src/core/sketch/gcs_model.h`, `gcs_model.cpp` | `Model`: a sketch as PlaneGCS works on it. The header declares the class, and what the rules of `gcs_rules.cpp` read (`point_of`, `line`, `circle`, `ellipse`, `arc`, `angle`, `numbers_of`, `pin`, `constant`, `add`); the file holds solving (`solve`, `newton`, `patient`, `closest`), the checks of a result (`met`, `arcs_hold`), the Jacobian and the free motions. Included by `solver.cpp`, `gcs_rules.cpp` and itself alone |
| `src/core/sketch/gcs_rules.h`, `gcs_rules.cpp` | `add_rules()`: what each constraint type becomes in PlaneGCS (see below), and the rules that PlaneGCS has no constraint for, or whose own one is singular where curves are joined: tangents at a joint, how far a point is to the left of a line (`to_left`), and two points that nothing separates along a line (`across`) |
| `shapes`, `suggest`, `regions`, `curves`, `spline`, `commands`, `views` | [Drawing in a sketch](sketch-drawing.md) |
| `src/core/sketch/missing.h`, `missing.cpp` | What is free of each [figure](sketch-rules.md#what-is-still-free): its moves and turn as a whole, and the sizes and places that are missing |
| `words`, `fits`, `clash`, `measure`, `part`, `figures`, `outlines`, `standing`, `lock_position` | [Rules of a sketch](sketch-rules.md) |
| `edit`, `fillet`, `offset`, `trim`, `mirror`, `spline_points` | [Changing a sketch](sketch-editing.md); they call `solve()` through `settle()` |
| `src/core/sketch/freedom.h`, `freedom.cpp` | Turns the free motions of an entity's numbers into directions: a move along a unit vector, a rotation about a point, or a change of size. |
| `src/core/sketch/steps.h`, `steps.cpp` | The sparse linear algebra: for a drag step the least change that meets the rules and a step towards the pointer along them, the damped step of `solve_patiently()`, for a clash the rows that no step can meet. |
| `ports/planegcs/` | The vcpkg port that builds PlaneGCS alone as a shared library. |

## What A-SOLV-1 says, and what is built

- P1: `solve(sketch)` and a `Drag` that is stepped to the pointer.
- P3: `analyse()` names the rules that disagree and the ones that repeat. `explained()` names the fewest rules that a new one fights and offers the fixes: [When a rule clashes](sketch-rules.md#when-a-rule-clashes).
- P4: `problem()` refuses a rule that does not fit its entities, and `Suggest` adds rules while drawing. `fits()` offers the [valid rules for a selection](sketch-rules.md#adding-a-rule).
- P5: placing parts on boards is not built.
- P6: the editing tools of [Changing a sketch](sketch-editing.md) use the solver.
- K1 is measured for a drag step, not for a whole solve.

## Solving and analysing

```mermaid
flowchart TD
  sketch["sketch::Sketch"] --> problem{"problem()"}
  problem -->|"something wrong"| rejected["rejected, with the reason"]
  problem -->|fine| model["Model: PlaneGCS parameters,<br/>geometry and constraints"]
  model --> solve["PlaneGCS DogLeg,<br/>least-norm LDLT"]
  solve -->|"met within 1e-6"| solved["solved: the new positions"]
  solve -->|"not met"| failed["failed: the old positions"]
  model --> diagnose["PlaneGCS diagnose"]
  diagnose --> analysis["Analysis: freedoms, directions,<br/>conflicting and redundant constraints"]
```

- `solve()` gives the same numbers for the same sketch, to the bit: PlaneGCS starts from the sketch's own positions, and
  `sketch_solve` checks it.
- PlaneGCS's `initSolution` drops constraints that conflict before it solves. `solve()` therefore checks every driving
  constraint itself afterwards, and reports `failed` when one is not met.
- `solve_quick()` tries the sparse Newton step alone, without DogLeg. The search for a clash solves many variants with it, since DogLeg is slow to give up on rules that cannot hold.
- A solution in which a line has shrunk to a point counts as none. PlaneGCS likes to shrink a line where it would have to turn it, so the search tries once more from a start that is turned a little.
- `unmet()` names the rules that the geometry does not meet where it is. `analyse()` looks at first derivatives only, so it does not see that a line of fixed length cannot reach between two [projected edges](projected-edges.md#following-the-source) that moved apart. The views add the two together.
- `independent()` goes through the driving rules in their order and gives those that say something the ones before them do not, by the derivatives of the freedom count; it stops when a given number of freedoms is left. The [shape of a library part](part-shapes.md) gets its rules this way.
- `analyse()` measures at the current positions. Reference geometry is held fixed; construction geometry counts like any
  other (R-SKT-002 C5). The free directions of an entity come from the null space of the constraint Jacobian,
  restricted to that entity's numbers.

## Which rules contradict

PlaneGCS works with dense matrices, so the time of `solve()` and `analyse()` grows with the cube of the sketch, and before its first step it looks for redundant rules, which takes about 3 s for the frame of 544 rules in `clash_wishes.h`. The search for a [clash](sketch-rules.md#when-a-rule-clashes) therefore avoids both for a large sketch:

```mermaid
flowchart TD
  near["What lies near the new rule, solved alone"] -->|"cannot hold"| clash["They clash"]
  near -->|"holds"| quick["The whole part that hangs on the new rule:<br/>solve_quick()"]
  quick -->|"solved"| fits["The rule is added"]
  quick -->|"not solved"| sparse["contradicting()<br/><small>one sparse factorization</small>"]
  sparse -->|"its rules alone, at most 50 entities, cannot hold"| clash
  sparse -->|"else"| patient["solve_patiently()<br/><small>from a little out of place</small>"]
  patient -->|"solved"| fits
  patient -->|"rules still in error, at most 50 entities, cannot hold"| clash
  patient -->|"else: not sure"| search["The search for the fewest rules"]
  search --> proof["Their part, at most 100 entities,<br/>solved thoroughly"]
  proof -->|"cannot hold"| clash
  proof -->|"holds, or larger"| whole["The whole part: solve()"]
  whole -->|"solved"| fits
  whole -->|"not solved"| clash
```

- `contradicting()` takes the errors of all rules and the Jacobian J at the current positions. The part of the errors that no step of the geometry can take away (`out_of_reach()` in `steps.cpp`) is a sum of rows that contradict each other, and the rules of those rows are blamed.
- It is a guess. It sees first derivatives only, so it may blame a rule that has no part in the clash, or none. That is why the blamed rules are solved before they count.
- [Projected edges](projected-edges.md) are no unknowns: they have no column in J, as they are constant in `solve()`. A rule between projected edges only has no row in J either, so its error is checked directly.
- `solve_patiently()` is `Model::patient()`: Levenberg-Marquardt steps of the sparse Jacobian (`damped_change()` in `steps.cpp`) that always lessen the errors, at most 100 of them, with a Newton step whenever the errors fell to a tenth. Without a solution, the rules that are still in error are those that fight there. A solution in which a line or circle shrank to nothing counts as none.
- A part of the sketch is a relaxation: everything in it may move. A small part that the solver cannot solve therefore does not prove a clash when it was started far away; the 22 rules of one wish in `clash_wishes.h` (3/15) held in the whole sketch although 50 entities of them failed alone. That is why a fight seen while the search halves the rules counts only after a thorough solve, and the whole part is solved when it does not.
- `effort()` counts the solves of a thread and the largest sketch that was solved thoroughly. Unlike a time, it is the same on every machine, and the tests limit it.

## Adding a kind of constraint

One place: `gcs_rules.cpp`. A type is an enumerator of `Type`, its name in `names` (a `static_assert` holds the two the same
length) and a `case` in `Translation::add()`, whose switch has no `default`: a type left out is a compile error
(`-Wswitch`). The type must also be in `types()` of `sketch.cpp`, which `problem()` reads; the compiler does not see that, the test `sketch_rules.every_type_reaches_the_solver` does. `add_rules()` throws
`std::logic_error` for a name it does not know, which `problem()` has refused before a `Model` is built. A rule PlaneGCS
lacks is a function of `gcs_rules.h` beside the others. Nothing of `Model` changes. Words, signs and menus are on
[Rules of a sketch](sketch-rules.md#to-add-a-kind-of-rule).

## Dragging

A `Drag` lives from press to release. Each `to(x, y)` is one step and tries three ways in turn:

| Way | What it does | When it is used |
|---|---|---|
| Pinned | Holds the point exactly at the pointer and finds the least change of everything else that meets the rules: Gauss-Newton with a sparse Jacobian, solved by `SimplicialLDLT` of J Jᵀ | Where the pointer can be reached |
| Nearest | Moves the point along the rules towards the pointer (one sparse KKT step), then back onto the rules with the same Newton step; halves the step when it does not come nearer | Where the pointer is out of reach, for example along a line that must stay horizontal |
| PlaneGCS | PlaneGCS's SQP with a temporary drag rule | Where both fail |

- Every way works from PlaneGCS's own constraint errors and gradients, so a rule means the same in a drag as in a solve.
- A step that would turn an arc round, or that meets no rule, leaves the geometry where the last good step left it.
- Locked numbers are written back exactly after each step, so a held line does not drift by rounding.
- PlaneGCS with a temporary rule solves densely: on 200 entities a step took tens of milliseconds. The sparse ways take
  under half a millisecond, which is why they come first.

`drag_sketch` is one step. The shell sends a drag's steps with one `group`, so the whole drag is one undo step
(R-SKT-003 C5).

## PlaneGCS without FreeCAD

The port downloads the eleven files of FreeCAD's `src/Mod/Sketcher/App/planegcs` and its licence at one commit
(`bdfd04f`, tag 26.3), each checked by its SHA-512. `ports/planegcs/CMakeLists.txt` builds them as
`unofficial::planegcs::planegcs`, shared on the desktop triplets so that the LGPL library can be replaced (A-BLD-1 K3).
FreeCAD's console and configuration headers and the parts of Boost.Graph that PlaneGCS includes are replaced by small
stand-ins of HackCAD's own in `ports/planegcs/standalone/`. One line of `Geo.h` is changed: it includes `<cmath>` instead
of a Boost header whose constants it does not use. Eigen is its only other dependency.

## Tests

| Test | What it checks |
|---|---|
| `sketch_solve.*` (`tests/core/sketch_solve_test.cpp`) | Solving, refusals, the same numbers twice, reference geometry (R-SKT-001) |
| `sketch_freedom.*` | Freedom counts and directions, conflicts and redundant constraints (R-SKT-002) |
| `sketch_drag.*`, `fixture/sketch_drags.keep_the_rules_and_the_shapes/0` to `/19` | Drags keep the rules and the shapes; twenty random fixtures of 5 to 200 entities with 500 random drags each, 10,000 in all (R-SKT-003) |
| `sketch_benchmark.a_drag_step_of_200_entities_fits_in_a_frame` | 300 drag steps of `sketch-200`, in up to 3 batches, each printed; the best 95th percentile (and its median) is recorded and fails above 16 ms (R-SKT-004 C1). Skipped in builds with sanitizers or without optimisation; in the simulator printed and [not judged](smoke-builds.md) |
| `clash_wishes.patient_solver` | `solve_patiently()` from far away, and the rules it names when there is no solution |
| `build.benchmarks` | `tools/benchmarks.py compare` fails a median more than 10% over that of the version before and names the benchmark (R-SKT-004 C2); CI runs it on every push, see [the comparison of times](ci.md#the-comparison-of-times) |

The fixtures are in `tests/core/sketch_fixtures.h`. The benchmark is its own program, so nothing runs beside it; it writes
`build/<preset>/benchmarks/sketch_drag_200.json`. On an Apple M-series Mac the median was 0.46 ms and the 95th percentile
0.49 ms; after the translation moved out of the header (#170) the median was 0.576 ms against 0.574 ms before, on the machine of that day.

## Debugging

- A drag that falls back to PlaneGCS is slow; count the fallbacks with a breakpoint in `Drag::to` at the `soft` branch.
- `Analysis::conflicting` names the constraints PlaneGCS found in conflict, `contradicting()` those that the sparse equations blame; `reason` holds what `problem()` refused.
- The repeatability limit, 1e-6 mm and 1e-6 rad, is `Status::solved`'s definition; a test that compares positions
  should use it, not exact equality, except for `solve()` twice on the same sketch.

## Known limits

- `Model::linearise()`, which a drag step and `solve_patiently()` use, counts the derivative twice when one rule names the same number twice, such as a line tangent to an arc at the arc's own end. Steps are smaller there than they need be (queued, #358). With the plain derivative six of the drag fixtures turned shapes over, so it stays, and `independent()` uses `Model::slopes()` instead (#339).
- The budget of R-SKT-004 C1 has been measured on a Mac only, not on the hardware floor.
- A clash in a large, almost fully defined sketch can still take more than 0.5 s, and the window waits meanwhile: 21 of 261 clashes of `clash_wishes.h`, the worst 4.7 s, which is the whole `solve()` of the frame. #177 stays open for it.
- In the iPadOS and WebAssembly [smoke builds](smoke-builds.md) PlaneGCS is a static library. The tests of the solver pass under Node.
