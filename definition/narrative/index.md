---
title: HackCAD Definition
def_version: 0.1.0
status: draft
updated: 2026-01-01
page_id: HOME
---

# HackCAD Definition

HackCAD (a working name) is a free, open-source desktop app for designing things and making them. It is built for the members of HackPGH, a makerspace in Pittsburgh, and open to any other makerspace. You click a face, sketch on it, and watch the solid change as you drag; every number stays editable afterwards. When the design is done, HackCAD produces what the shop needs: print files, cutting plans, drawings, or machine code that has been simulated first.

It runs on Windows, macOS and Linux. There is no subscription and no account, and your files stay on your computer.

This part of the site says **what** HackCAD is for and what it must do. It does not say how the screens look or how the code works; that is in the [design](../design/index.md) and the [specification](../specification/index.md).

## Why it exists

Members want the ease of Shapr3D with real precision, at no cost and on terms that cannot change under them. No tool they use today offers all three: Fusion's terms change and it needs a subscription, Shapr3D has no hobby pricing, SketchUp is imprecise, and FreeCAD is hard to learn. Members also redraw the same motors, screws, boards and lumber in every project.

The goals for version 1:

1. A first-time member models a simple part for their craft within 15 minutes, after a 10-minute built-in tutorial.
2. Every dimension stays editable, and the model rebuilds.
3. Each craft gets a project type of its own, on one shared core.
4. Parts can be assembled and test-fitted on screen, with a library of standard parts and stock.
5. The output is ready for the shop: toolpaths with a simulation, STL, 3MF, DXF, SVG and printed plans.

HackCAD is not for organic modelling (Blender stays the tool for that), stress analysis, four- and five-axis machining, cloud collaboration, or circuit boards with more than two layers. Slicing for 3D printing stays in the member's slicer.

## Who it is for

Most members are beginners or have some CAD experience, and they set the bar for how easy things must be.

| Person | What they bring | What HackCAD gives them |
|---|---|---|
| Beginner | A first CAD tool, or Tinkercad | Guided mode: one step at a time, plain words, safe defaults |
| Some experience | SketchUp, Fusion or FreeCAD | The same tools with shortcuts, named values and formulas |
| Experienced | Professional CAD | Every tool within reach through Show all tools; not who the app is designed around |
| Space admin | Runs the shared PCs and machines | Offline installers, a shared parts library, no accounts |

## Four project types

A new project starts with the question "what are you making?". The answer sets the starting point, units, tools, library shelves and exports. The model underneath is the same, so any tool can be used in any project and the type can be changed later.

| Type | You start from | Units | You get |
|---|---|---|---|
| Woodworking | Lumber or sheet stock | Inches, in fractions | Printed plans, cut list, DXF |
| 3D print | The build plate of your printer | mm | STL, and 3MF with colours and plates |
| Electronics | A board outline, a breadboard, or a linked KiCad board | mm | Milled boards, enclosures, assemblies |
| Machining | Bar, plate or tube | Inches or mm, three decimals | Drawings with tolerances, DXF, STEP |

Real projects mix methods, so each part also has its own process: printed, cut, laser-cut, milled, cast or bought.

## Stages and releases

HackCAD is built in stages. A stage ends when a set of steps from the nine [tutorials](../implementation/guide/index.md) can be done in the app on all three systems. The [implementation plan](implementation-plan.md) lists the work in each stage.

| Stages | What arrives | Release |
|---|---|---|
| S0 to S5 | Foundations, sketching, named values, solid features with history, and 3D printing | **0.1**: a member prints a multicolour part |
| S6 to S9 | Shared library, drawings, woodworking, machining | **0.2**: the shop builds from a plan |
| S10 and S11 | CNC toolpaths with simulation, relief carving, milling circuit boards | **0.3**: a board and a router table are milled |
| S12 to S15 | Assemblies, mechanisms, electronics, realistic materials | |
| S16 | Installers, built-in tutorial, speed on old PCs, all nine tutorials from start to end | **1.0** |

Releases 0.1 to 0.3 are unsigned builds for testers. An iPad app and a web version come after 1.0 and are not part of this plan.

## How to read it

Features are grouped by area, for example [Sketching](features/skt.md), [Woodworking](features/wood.md) or [CAM](features/cam.md). Each feature has an ID such as F-SKT-3 and says:

- **Problem**: what is hard for members today.
- **Change**: what they will be able to do, in plain words.
- **Use cases**: who does it, starting from what, and what they end up with.

Features say nothing about buttons or code. The design and the specification cite the feature IDs, so you can follow any screen or rule back to the reason for it. Notes such as SRC-15#p14 point to a page of a source document. If a document and this definition disagree, the definition counts. The [change history](meta/change-history.md) lists every version.

## Revision history

| Version | Date | Change |
|---|---|---|
| 0.1.0 | 2026-01-01 | Initialized |
