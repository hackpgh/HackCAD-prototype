---
title: Machining jobs
---

# Machining jobs

How a job for a CNC machine is set up on the CAM tab, as the code is built (#90). It implements R-CAM-001 to R-CAM-004 on the screens
SCR-CAM-01 and DLG-CAM-01, keeps the machine as M-CAM-1 and the job as M-CAM-2, and is the job part of A-CAM-1. This is the base of the CAM tab. Bits and speeds are on their own page, [Tool library and speeds](tool-library.md);
so are the toolpaths for [pockets and contours](toolpaths.md) and for [holes, lines and the top](hole-and-line-toolpaths.md). The [simulation](toolpath-simulation.md) checks a job, and what holds the blank. [G-code](g-code.md) is written once nothing stands in its way.

## What a member can do

- On the **CAM** tab, **Job setup** asks which machine cuts, what lies on it and where its zero is. **Create job** makes the job with Setup A and the [cuts that its model asks for](toolpaths.md#which-cuts-a-part-asks-for).
- The **blank** is the part with a margin around it, a piece of a sheet, board, flat bar or plate from the [stock library](stock.md), or
  another body of the project. It is drawn around the part as a tinted block, and its size stands in the panel beside the travel of the machine.
- A blank that is larger than the machine can move turns the size line red and says both sizes. The job cannot be made then, nor when the blank
  does not hold the part. For a machine whose travel nobody entered the line says "Travel not known", never that it fits.
- The **zero** is a marker with three coloured axes on the blank. It starts at the top, front-left corner. Another corner, the middle of an edge or the
  centre is chosen in the panel, by a click on the blank, or by dragging the marker there; **Pick a point** takes any place on the blank.
  What the zero and the stock margin are is explained in one line on hover and on keyboard focus.
- The properties show the job: machine, blank and fit in one line, then the setups with their operations. **Add setup** asks [how the blank is turned](two-sided-jobs.md)
  and puts pins into its margin. Alt+Up and Alt+Down change the order of the operations, the right-click menu turns them off and deletes them.
- An operation is planned with its bit and speeds, and the job lists its bits as T1, T2 and so on ([Tool library and speeds](tool-library.md)).
- A project can have several jobs. Everything is an undo step.

## How the parts fit together

```mermaid
flowchart TD
  data["data/machines/*.json<br/><small>the built-in machine</small>"] --> load["cam: machines<br/><small>src/core/cam/machine.cpp</small>"]
  own["machines/ of the space and of the member"] --> load
  load -->|"hc_load_machines"| library["MachineLibrary<br/><small>read on another thread</small>"]
  library -->|"machines as arguments"| views["views job_plan and jobs<br/><small>src/core/cam/views.cpp</small>"]
  document["Document<br/><small>jobs, setups, operations</small>"] --> views
  views -->|"job_plan"| panel["JobPanel, ZeroField"]
  views -->|"jobs"| overview["JobOverview, SetupTree, CamBar"]
  views -->|"box and frame"| layer["BlankLayer<br/><small>blank and zero marker</small>"]
  panel & overview & layer --> mode["CamMode"]
  mode -->|"add_job, change_job, add_setup, …"| document
```

| File | What it does |
|---|---|
| `data/machines/shapeoko-3-xl.json` | The built-in machine, each value with its source and the date it was read |
| `src/core/cam/machine.h` | A machine, the three layers of files, what keeps it from being ready, and the check of its G-code template |
| `src/core/cam/job.h` | The records in the project: job, blank, zero, setup, pin, operation |
| `src/core/cam/placement.h` | Where the blank is, whether it holds the part and fits the machine, and the zero and axes of a setup in the model |
| `src/core/cam/commands.cpp`, `views.cpp` | The [commands and views](document.md#commands) |
| `src/core/hc_machines.cpp` | `hc_load_machines`, `hc_machines_text`, `hc_free_machines` |
| `src/shell/cam_mode.h` | What happens on the CAM tab: reads, commands, the panel and the view |
| `src/shell/job_panel.h`, `zero_field.h` | Job setup |
| `src/shell/job_overview.h`, `setup_tree.h`, `cam_bar.h` | The job in the properties and the toolbar of the tab |
| `src/shell/blank_layer.h` | The blank and the zero marker in the view, and what a click or a drag on them means |

A job keeps the ID and the name of its machine and nothing else of it. When no library holds the machine, the job says so and stays as it is.
Whether the blank fits is worked out each time and never stored, so it is right after the part changes. A job has one zero. It is read on the blank
as it lies in each setup, so "top, front-left" of a flipped setup is the corner that is top, front and left after the flip; a picked point stays
where it is on the blank. The zero does not change from where depths count: that is [the top of the blank](toolpaths.md#from-where-a-depth-counts) as it lies in the setup.
A setup starts from [what the setups before leave of the blank](toolpaths.md#what-the-setups-before-leave). It says what has to be cut first, and the blank in the view is as thick as it is then.

A job cuts a part as it stands in Model. What [Assembly](assembly.md) places is never offered as part or as blank, and moving a placed part changes
nothing in the job.

A [circuit board](circuit-boards.md) drawn in HackCAD can be the part of a job like any other. The job sees its outline, thickness and copper, so a
changed trace makes the job [out of date](board-milling.md#a-board-drawn-in-hackcad) until it is updated. The components on the board are bodies of their own and stand in the same list.

An operation keeps its bit, what the cut asks of it (`need`) and its settings. The job keeps the material, when a member chose one, and the bits it uses. What an operation cuts is kept
as the lasting names of the faces; its path is never kept. A field that this version does not know is kept.

## Machines

A machine is one JSON file. HackCAD brings one; a file in the folder `machines` of the space replaces it when it has the same ID, and one in
the member's own folder replaces both, always as a whole. A file with a mistake is left out and reported. A machine is **ready** when nothing
is missing that G-code needs: travel, feeds, spindle and a template without mistakes. One that is not ready can plan a job. The panel says what is missing, and opens the [setup of the machine](machine-setup.md) to fill it in.

### Where the values of the Shapeoko 3 XL come from

All were read on 2026-12-28. The file names the source of each value.

| Value | In HackCAD | Source |
|---|---|---|
| Travel | 812 × 406 × 76 mm | [SparkFun, Shapeoko XL with Z-Plus](https://www.sparkfun.com/shapeoko-xl-z-plus-no-router-69mm.html): 812.8 × 406.4 × 76.2 mm. The maker's page of [January 2020](https://web.archive.org/web/20200108054859/https://carbide3d.com/shapeoko/) says 16 × 33 in, [Easel](https://easel.com/partners/machines/carbide3d-shapeoko-3) 33 × 16 × 3 in |
| Highest feed | 5000 mm/min on all axes | Settings of the controller in the [Shapeoko wiki](https://web.archive.org/web/20201111215629/https://wiki.shapeoko.com/index.php/Shapeoko_3) of 2020, for a machine with a belt on Z |
| Spindle speed | 12,000 to 30,000 rpm, set by hand | [Carbide Compact Router](https://shop.carbide3d.com/products/carbide-compact-router). The machine is sold without a router |

The smaller figure was taken where sources differ. Because the travel is in whole millimetres, a blank of exactly 16 in (406.4 mm) does not fit.

## Known limits

- **The travel was not compared with the real machine.** Nobody has measured it yet. That has to be done before the first cut (R-CAM-004 TC-M1), and so
  has a look at which router, Z axis and firmware settings the machine at the space has.
- **No cuts for reliefs** (#99). Relief in the toolbar makes the [body](reliefs.md). The list of what stays uncut names it, and so does the message with the G-code.
- **The blank is a box** along the axes of the model. A blank body, such as a casting, counts with its outer box, for the paths too; only the [simulation](toolpath-simulation.md) and the check of the grip take its real shape.
- **Room for clamps** beside the blank is not part of this check; nor is the height of the blank against the travel in Z. The simulation finds a move that goes further than the machine, also in Z.
- **A piece from the stock library** has to be as thick as the part or thicker: "3/4 in" plywood is 23/32 in, so it does not hold a part of exactly 3/4 in.
- **A circuit board** has [a page of its own](board-milling.md), for boards drawn in HackCAD and for imported files.

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-28 | The page: jobs, blank, zero, setups and the built-in machine (#90) |
| 2 | 2026-12-28 | Jobs and Assembly in one project (#90) |
| 3 | 2026-12-30 | A setup starts from what is left of the blank (#425) |
| 3 | 2026-12-28 | A circuit board as the part of a job (#90) |
| 4 | 2026-12-28 | Operations with bit and speeds, material of a job (#91) |
| 5 | 2026-12-30 | The elements of the architecture that the page realizes (audit, #402) |
| 6 | 2026-12-30 | A new job has the cuts of its model; toolpaths have their own page (#92) |
| 7 | 2026-12-30 | Holes, lines and facing have toolpaths too (#93) |
| 8 | 2026-12-30 | From where depths count, whatever the zero is (#423) |
| 9 | 2026-12-31 | A board drawn in HackCAD has a job (#125) |
| 9 | 2026-12-30 | What holds the blank is part of a setup, and the simulation has its own page (#95) |
| 10 | 2026-12-31 | Add setup asks how the blank is turned; both sides have their own page (#94) |
| 11 | 2026-12-31 | The list says when posted files no longer match the job (#96) |
| 12 | 2026-12-31 | A circuit board from files can be milled; it has its own page (#100) |
| 13 | 2026-12-31 | New machine, Finish setup and Change setup (#97) |
| 14 | 2027-01-01 | A job names the reliefs it does not cut (#98) |
