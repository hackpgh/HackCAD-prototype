---
title: Simulation of a job
---

# Simulation of a job

How HackCAD cuts a job on the screen, finds what would go wrong, says how long it takes and checks what holds the blank, as the code is built (#95).
It implements R-CAM-020 to R-CAM-022 on the screens SCR-CAM-03 and DLG-CAM-01 and is the simulation part of A-CAM-2 (P1 to P4). It takes the job from the
[machining jobs](machining-jobs.md), the moves from the [toolpaths](toolpaths.md) and the bits from the [tool library](tool-library.md).

!!! warning "A clean simulation is not a safe cut"
    The simulation checks the job as it is planned, on a blank as it was entered. It does not know whether the bit bends, wobbles or is worn, whether the part or an offcut comes loose, whether the
    zero is set right, or where a clamp stands that nobody entered. No result was compared with a real machine or with another simulator. The panel says this with every result, also with a clean one.

## What a member can do

- **Simulate** in the toolbar cuts the blank in the view and checks every move. The window stays usable, and **Cancel** stops it. A simulation that was stopped or that failed counts as none.
- The panel says "0 warnings. Ready to post." or how many problems there are. Each problem names its kind, operation, setup and size, such as "Gouge", "2 Pocket · Setup A · 1 mm too deep".
  A click on it goes to the move, turns the view to the place, draws it in red and chooses the operation.
- The scrubber under the view goes to any moment of the job. **Play** and **Step** play it at the speed of the machine, 10 or 50 times as fast, or all of it in 30 seconds.
- The panel lists the run time of each setup, the sizes that holes and floors get, what the simulation does not know, and what is good to know.
- **Job setup** asks what holds the blank: clamps, a vise with soft jaws, or tape. Clamps are placed by numbers and drawn in the view; for a vise the face that sits in the jaws is clicked, and the panel says how much of the jaws touches it.
- After any change that matters the result says "Changed since this simulation" and counts no more. The [list of the job](machining-jobs.md) says it too.

## How the parts fit together

```mermaid
flowchart TD
  document["Document<br/><small>job, setups, operations</small>"] --> program["program<br/><small>blank, part, machine and all moves</small>"]
  paths["toolpath"] --> program
  left["remaining<br/><small>what the setups before leave</small>"] --> program
  grip["check_grip<br/><small>clamps and jaws</small>"] --> program
  program --> times["timed<br/><small>when each move begins and ends</small>"]
  times --> simulate["simulate<br/><small>cells of 0.1 mm, findings</small>"] & playback["Playback<br/><small>larger cells, any moment</small>"]
  simulate --> report["simulation_report"]
  playback --> tiles["StockPicture<br/><small>triangles by tile</small>"]
  report --> panel["SimulationPanel"]
  tiles --> layer["SimulationLayer"]
  player["SimulationPlayer<br/><small>the clock</small>"] --> layer & bar["SimulationBar"]
```

| File | What it does |
|---|---|
| `src/core/cam/program.h` | Everything that a simulation starts from. The [files of a job](g-code.md) start from the same |
| `src/core/cam/run_time.h` | The moves in their order with the ways between them, and their times |
| `src/core/cam/stock_field.h` | A blank as heights over its plan, the shape of a bit with its holder, and what a move takes away |
| `src/core/cam/part_heights.h` | How high the finished part is, seen from above and from below |
| `src/core/cam/simulation.h`, `uncut.cpp` | The checks |
| `src/core/cam/playback.h`, `stock_picture.h` | The blank at any moment, and its triangles |
| `src/core/cam/grip.h`, `workholding.h` | What holds the blank, and whether enough of it is held |
| `src/core/cam/job_key.h` | The key that tells whether a result still belongs to the job |
| `src/core/hc_simulation.cpp` | The C functions `hc_take_simulation`, `hc_run_simulation`, `hc_seek_simulation`, `hc_simulation_tile` and `hc_free_simulation` |
| `src/shell/cam_simulation.h` | Runs it on another thread and drops an answer that is out of date |
| `src/shell/simulation_desk.h` | Puts player, view, scrubber and panel together |
| `src/shell/workholding_field.h`, `hold_shapes.h` | The choice in Job setup, and the clamps and jaws in the view |

## What is checked

The blank is a field of heights with cells of 0.1 mm or smaller, one height for the top and one for the underside. Each move takes away what the bit covers on its way, in the order of the job, through all setups. A setup therefore cuts what the setups before it left.

| Finding | When |
|---|---|
| Gouge | The bit goes more than 0.1 mm into the finished part, or more than 0.1 mm deeper into the board under the blank than intended |
| Uncut material | After the last setup more than 0.1 mm stands on a face that an operation was to cut |
| Rapid move through stock | A move above the blank meets material, with the bit or its holder |
| Bit too short | The holder or the shank would rub on the blank |
| Too close to a clamp or pin | The bit or its holder comes nearer than 2 mm to a clamp or a jaw that was entered, or nearer than 1 mm to a registration pin |
| Out of travel | The setup needs more way than the machine has |

With a [height map](height-map.md) the blank is as uneven as it was measured, and the isolation is checked against that surface.

What the round or pointed shape of a bit leaves in a corner is a note under "Good to know" and no problem.
The limits are fixed, and all of it runs on the processor. The findings are therefore the same on every computer and at every speed of playback.

A warning too many was preferred to one that is missing. When a check could not be made, because a machine does not say its travel, no clamp was placed or the thickness of the blank [is not certain](toolpaths.md#what-the-setups-before-leave), the result says that nobody checked it.

## Jobs with two sides

A second setup goes through the same [turn](two-sided-jobs.md) as its paths, its sentence and its animation. The simulation cuts it on the blank as it then lies, with the pin holes and everything else that setup A took away.

- **Pins are obstacles** in every setup after the one that drills their holes, as round posts. They count as standing in the lower half of the blank, which is the length that the setup sheet asks for. A longer pin is not known, and the result says so.
- **Holes for pins** go 6 mm into the board, and other cuts through the blank a little. That is no problem; more than 0.1 mm deeper than intended is a gouge "deeper into the board than intended".
- **A pin hole in the part**, which a member has to choose, is a note and no gouge.
- **A blank that no two pins hold** in its place is simulated as if it lay exactly right. The result says that nobody can tell.

## Run time

Every move gets faster and slower as the machine can, and a corner is taken as fast as Grbl takes it. A change of the bit counts as 30 s and the start of the spindle as 3 s.
The Shapeoko 3 XL counts with 400 mm/s², which is published for a Shapeoko 3; the larger XL may be set slower, so its own `$120` and `$121` are worth a look. Another machine counts with the same number until its profile has its own `acceleration`, and the result says so.

In the tests an independent calculation follows the same moves in small steps of time. For the router table top the two differ by 0.2 %. How long a real machine takes was not measured.

## Playback

`Playback` keeps the whole blank every so often and cuts on from the last state before the wanted moment, so any moment is there at once. Only the tiles that changed get new triangles.
On one Mac, in a build without optimisation, half of the frames of the router table top at 50 times the speed took 0.02 ms in the core, 95 % less than 4 ms and the longest 22 ms; going to any moment took 6 ms, and the whole simulation 6.6 s.
The 60 frames a second of R-CAM-021 on the minimum hardware were not measured. With reduced motion the picture moves in steps.

## What holds the blank

- **Vise.** The picked face is measured on the blank that lies in the setup: the part, the plate, or a body such as the as-cast one. The check warns when a jaw touches with less than 50 % of its area, when the wall between the jaws is thinner than 6 mm, or when the face is more than 0.5 mm out of flat. It gives the cause and the value.
- **Clamps.** They stand where the member put them. The simulation keeps the bit away from them. Whether they hold tight is not checked.
- **Pins.** A clamp or a jaw that stands on a registration pin, or where its hole is drilled, is named with the pin. A vise under a blank on pins gets a warning, because the pins need a board to stand in.
- **Tape, no clamp, no choice.** Nobody can check these, so they are never green. The member confirms with **I have checked the grip**.

A confirmation holds for exactly this blank and this holding. After a change of the part, the blank, the clamps or the pins the question comes again.
The three limits are assumptions, and so are the 50 mm that a jaw is thick.

## For G-code

[Posting](g-code.md) needs a complete simulation of the job as it is now, without a finding. It compares the moves themselves with those of the simulation, and not only the key.
The window sends the keys of complete simulations to the view `jobs` as `simulated`, which says in `post` why a job cannot be posted yet.

The ways between the cuts are the ones that a file has: straight up to the safe height, across, and down again. They are simulated with the clamps and the travel of the machine like every other move. What a member does at a stop, and the way to zero before the first move, are not.

## Known limits

- **Not compared with reality**, neither the findings nor the run time.
- **Assumed:** a holder 35 mm wide, drill points of 118° when the bit does not say another, 400 mm/s² and 3 s for the spindle.
- **Curved faces** of the part are known to within the size of their triangles; the result names it.
- **The picture is coarser** than the check: its cells are larger for a large blank, and the blank has the colour of wood whatever it is made of.
- **Clamps are blocks.** Their shape, their screws and the inside of a vise are not known.
- **Two results at once** are not kept: another job has to be simulated again.
- **Registration pins** count with the length that the setup sheet asks for, and the view draws them as square posts. The board under the blank is not drawn, and its thickness is not known.

## Tests

| Test | What it checks |
|---|---|
| `simulation_test.cpp` | One planted fault for each kind of finding, with its number, place and size; what is left of the blank against an independent sweep of the bit |
| `simulated_pins_test.cpp` | Bit and holder beside a pin, holes that go too deep into the board, a pin in the part; on 24 random jobs with two setups, both sides against the independent sweep |
| `playback_test.cpp` | Any moment of the router table equals playing up to it; the run time against an independent calculation |
| `grip_test.cpp` | The cast side plate, each bad grip with its cause, what nobody checked, confirming and asking again |
| `stock_picture_test.cpp` | The triangles enclose what is left; only changed tiles are renewed; the time of a frame |
| `simulation_api_test.cpp` | When a result stops to count, wrong requests |
| `viewport_simulation_test.cpp` | The CAM tab: result, findings and their moves, keys, the clock, a change, Cancel |
| `viewport_workholding_test.cpp` | Clamps, vise and tape in Job setup and in the view |

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-30 | The page: checks, playback, run time and workholding (#95) |
| 2 | 2026-12-31 | Jobs with two sides: the turned blank, registration pins, the board, a clamp on a pin (#94) |
| 3 | 2026-12-31 | The ways between the cuts are those of the G-code; the keys go to the list of jobs (#96) |
| 4 | 2027-01-01 | A blank as it was measured (#101) |
