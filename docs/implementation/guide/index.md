---
title: "User guide"
---
# HackCAD user guide

HackCAD (working name) is a free, open-source desktop CAD app built for members of HackPGH (Hack Pittsburgh) and open to any makerspace. It pairs FreeCAD-class parametric modelling and assemblies with a Shapr3D-style direct workflow: click any face, sketch on it, and watch the solid update live. It runs on Linux, Windows and macOS, with no subscription, no account and local files.

!!! info "Written during UX design"
    The tutorials and the reference guide in this section were written during UX design, before the app existed. They describe the intended behaviour of HackCAD, and screens may differ from the finished app.

## Who it is for

HackCAD is for novice and intermediate makerspace members across four crafts: woodworking, 3D printing, electronics and metalwork (machining). Most arrive from Tinkercad, SketchUp or Fusion. The goal is that a first-time member models a simple part for their craft within 15 minutes, after a 10-minute built-in tutorial.

- **Novices** (the primary audience) get guided mode: project templates, step-by-step tools, plain-language names, safe defaults and inline hints. Guided mode is on by default and fades per tool as you succeed: a tool's hint is complete for three uses, short for three more and then gone, and its list of steps goes with it. **Help ▸ Reset hints** brings them all back.
- **Intermediate users** (also primary) turn guided mode off and keep the same tools with shortcuts, parameters and expressions.
- **Advanced users** are supported: every tool stays reachable through Show all tools, though they are not the design target.

## Project types

The start screen asks what you are making, not which tools you want. Each project type is a profile over the same core: it sets the starting template, units, visible tools, library shelves, drawing style and export presets. The model underneath is identical, so a woodworking project can still use a 3D-print tool, and any document can switch type. Each type speaks its craft's own words.

| Project type | For | Starts from | Units | Vocabulary and tools | Main outputs |
|---|---|---|---|---|---|
| Woodworking | Furniture, cabinets, shop jigs | Lumber or sheet stock | Inches, fractions to 1/32 | Dado, joinery, cut list, grain, cut from stock, exploded view | Printed dimensioned plans, cut list, DXF for CNC |
| 3D print | Multipart and multicolour prints, functional parts | The chosen printer's build plate | mm | Clearance, build plate, shell, split with pins, colour per body, orient | STL, 3MF |
| Electronics | Custom PCBs, enclosures and mounts, small robots, ESP32 projects | A board outline, or a linked KiCad board | mm; trace widths in mm or mil | Trace, footprint, place component, route, enclosure from board | Milled boards, STL, assemblies |
| Metalwork (Machining) | Metal brackets, plates, fixtures, castings | Bar, plate or tube stock | Inches or mm, 3 decimals | Tolerance, hole table, thread callouts, fits, casting patterns | Toleranced PDF drawings, DXF, STEP |

A part's fabrication process also matters, not just the project type: every body carries a process chip (print, cut, laser, CNC, cast or bought) that decides which tools and exports apply to it. Most real projects mix methods, and tool sets (Motion, Electronics, CNC toolpaths) add tools to a project without changing its type.

## Your first ten minutes

HackCAD has a short tutorial for each project type. It runs in the program itself, and you make a real part with the real tools.

| Tutorial | For | You end with |
|---|---|---|
| Phone stand | 3D print | A file for the printer |
| Shelf | Woodworking | A plan with the boards to cut |
| ESP32 case | Electronics | A file for the printer |
| Drilled bracket | Machining | A drawing as a PDF |

1. On the start screen, choose what you want to make. Press **Start** on the card of the tutorial. You can also open the menu **Help** and choose **Tutorials**.
2. Do what the panel says, one action at a time. A ring and an arrow show where to click.
3. The step is ticked when the part is right. Any way to get there counts.

You cannot get stuck:

- **Show me** shows where to click and what to type.
- **Skip step** does the step for you.
- **Undo to the last step** appears when you changed something else.
- **Leave tutorial** stops at any time. The start screen offers to continue at the same step later.

A tutorial has its own project file. Your other projects are not changed.

## Tutorials

Each tutorial is a complete walk-through with a screenshot of every step. Start with whichever matches your craft; all of them teach ideas that carry over to the others.

### Woodworking

- [Router Table Top (S3)](tutorials/router-table-top.md): design and machine a 20 × 14 in benchtop router table top from one piece of MDF, using Model, Drawing and CAM.
- [Lift-Top Coffee Table](tutorials/lift-top-coffee-table.md): a walnut table with turned maple legs, mortise and tenon joinery, a lift-up top and a CNC-routed inlay, finished with a cut list and shopping list.
- [CNC Mill Stand and Control Panel](tutorials/cnc-mill-stand.md): a rolling plywood stand with drawers and an angled ESP32 control pod, mixing woodworking, laser, 3D print and electronics in one project.

### 3D printing

- [Gridfinity-Style Storage Bins](tutorials/gridfinity-bins.md): one parametric bin becomes a whole set, with a baseplate, variant table, batch export and a shared template.
- [Flying Toaster Desk Toy](tutorials/flying-toaster.md): a printed toy with flapping wings driven by a four-bar linkage and a motor, LED slots, and multicolour plates.
- [Two-Axis Camera Slider](tutorials/camera-slider.md): a motorised slider with a belt-driven carriage and a geared pan table, using joints, fitted parts, module wiring, a motion study and a firmware config.

### Electronics

- [Breadboard Night Light to Milled Board (S9)](tutorials/breadboard-night-light.md): plan and test a light-sensing night light on a half breadboard, then promote the same circuit to a single-sided board milled on the space's CNC.
- [Retro Handheld (S6)](tutorials/retro-handheld.md): a Switch- or Steam Deck-style handheld with a milled controller board, an interlocking printed case and printed button caps.

### Metalwork

- [Cast-Frame CNC Side Plate](tutorials/cast-frame-side-plate.md): a cast and machined aluminium side plate, following one part through its finished, pattern and as-cast states.

## Reference

The [reference guide](reference/index.md) lists every HackCAD tool and idea on one or two lines each.

- [Parameters](reference/parameters.md)
- [Constraints and dimensions](reference/constraints-and-dimensions.md)
- [Worked examples](reference/worked-examples.md): corner radii and a bracket angle
- [Sketch tools](reference/sketch-tools.md)
- [History and reusing sketches](reference/history-and-sketches.md)
- [Features and modifiers](reference/features-and-modifiers.md)
- [Assembly, motion and output](reference/assembly-and-output.md)
- Helpers and checks: [modelling and shop](reference/helpers-modelling.md), [assembly and electronics](reference/helpers-assembly-electronics.md), [printing and library](reference/helpers-print-library.md)
