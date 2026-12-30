---
title: "Features: CAM"
def_version: 0.12.4
status: draft
updated: 2026-12-30
page_id: FEAT.CAM
---

# Features: CAM

### F-CAM-1 — Jobs, setups and two-sided flips

**Requires:** F-FAB-1, F-XCH-4

**Problem.** Members name CNC software as one of their most common complaints (SRC-15#p53). "Zero" and "stock margin" are new ideas to woodworkers, and the flip axis and pins are easy to get wrong at the machine (SRC-20#p26).

**Change.** A job is described in a few plain choices. HackCAD sizes the blank, checks that it fits the machine, shows zero on the stock, and places the pins so a flipped blank goes back in exactly the same place. The same sides can be exported for other CAM programs.

**What it covers.**

- A job names a machine, a stock blank, a work zero and one or more setups, each holding an ordered list of operations (CM-1, Must).
- The stock is the part plus a margin, an item from the stock library, or another body of the part such as the as-cast body (Must; SRC-22#p14, step 12).
- Zero and stock margin each have a one-line explanation, and zero is shown as a marker on the stock (UF-26, Must).
- A flipped setup turns the blank about the X or Y axis and locates it on registration pins placed on that axis (CM-1, MX-3, Must).
- The flip is shown as a short animation, the pin holes are checked against each other, and the flip direction is printed on the setup sheet (UF-27, Must).
- Each side can be exported as DXF or SVG with one layer per cutting depth, for use in other CAM software (MX-3, Must).

**Done when.**

- With the 20 x 14 in table top and a 1/2 in margin, the job's blank is 21 x 15 in, it is reported to fit the Shapeoko 3 XL, and one setup is created with an operation for every machining feature on the model (SRC-20#p18, step 16) (UC-1).
- The zero marker is visible on the top front-left corner of the stock, and the explanation of Zero and of Stock margin can be read without leaving the job (SRC-20#p18, step 16) (UC-1).
- A blank larger than the machine's travel is refused with both sizes stated (UC-1).
- Adding a setup flipped on X drills two registration pin holes first in setup A, puts the recess pocket and then the outline with tabs in setup B, and reports that the pin holes line up (SRC-20#p22, step 20) (UC-2).
- A pin hole that would not return to the same place after the flip is reported with the size of the error, and the job cannot be posted until it is corrected (UC-2).
- Exporting a side gives one closed-contour file per side with the cutting depth in each layer's name (UC-3).

**Note.** The work zero is where the member touches off the bit on the real blank. HackCAD cannot see where the blank sits on the machine, so it checks sizes, not position.

**F-CAM-1.UC-1 — Set up a job on a blank**

**Actor:** Member with a model that has machining features.

**Precondition:** The model has at least one body to be machined; a machine profile exists.

**Goal:** Tell HackCAD which machine, blank and zero to use.

**Outcome:** A job exists with a blank that fits the machine, a visible zero, and one setup filled with the model's operations.

**F-CAM-1.UC-2 — Add the other side**

**Actor:** Member whose part is cut from both faces.

**Precondition:** A job with one setup exists.

**Goal:** Machine the second face in register with the first.

**Outcome:** Both setups share two pin holes that line up after the flip, and the member knows which way to turn the blank.

**F-CAM-1.UC-3 — Hand a side to other CAM software**

**Actor:** Member or staff using another CAM program.

**Precondition:** A job with at least one setup exists.

**Goal:** Get clean outlines with depths.

**Outcome:** One DXF or SVG file per side with a layer per depth.

### F-CAM-2 — 2.5D operations

**Requires:** F-CAM-1, F-CAM-3, F-MACH-3

**Problem.** CAM programs usually make members select geometry again and enter depths the model already knows. Bore, tap and helical are unfamiliar terms (SRC-22#p22).

**Change.** Operations come from the features on the model and stay linked to them. Hole types bring their own operations, each with a one-line explanation, and toolpaths refresh as the model changes.

**What it covers.**

- Machining intent on a feature records the operation, the tool, the depth and the side, and is evaluated like any other feature (MX-2, Must).
- The operations are facing, pocket, contour with holding tabs, drill, bore, tap, countersink, engrave and V-carve (CM-2, Must).
- A hole's type chooses its operations, such as spot, drill and tap for a tapped hole (UF-45, Could).
- Every operation name carries a one-line explanation (UF-45, Could).
- Toolpaths follow the model: an edit regenerates them in under 2 s for 2.5D work (SRC-15#p56, Must).

**Done when.**

- The router table top's job opens with five operations made from the model, with no operation entered by hand (SRC-20#p19, step 17) (UC-1).
- The outline is cut last and leaves tabs that hold the part in the blank (SRC-20#p22, step 20) (UC-1).
- Picking the side plate's tapped-hole group creates spot, drill and Tap M5 operations (SRC-22#p15, step 13) (UC-2).
- The bearing bore is cut to the model's Ø22 H7 limits, 22.000 to 22.021 mm, with a 0.1 mm spring pass (SRC-22#p15, step 13) (UC-2).
- Changing a pocket's size or depth updates its toolpath in under 2 s, and the job shows that it must be simulated again (UC-3).
- A pocket with a corner or slot too narrow for the chosen bit says so and names the narrowest place, and never cuts outside the pocket (UC-1).

**F-CAM-2.UC-1 — Cut features already on the model**

**Actor:** Member with a job set up.

**Precondition:** The model has pockets, holes, text or an outline to cut.

**Goal:** Get toolpaths without redrawing the shapes.

**Outcome:** Every feature has an operation with a depth, a side and a bit, in a safe order.

**F-CAM-2.UC-2 — Machine holes to their specification**

**Actor:** Member finishing a casting or plate.

**Precondition:** Holes carry a thread or fit.

**Goal:** Get the drilling, tapping and boring that the holes ask for.

**Outcome:** Each hole group has the right sequence, with sizes read from the model.

**F-CAM-2.UC-3 — Change the model after setting up CAM**

**Actor:** Member revising a part.

**Precondition:** A job with toolpaths exists.

**Goal:** Keep the job in step with the model.

**Outcome:** Affected toolpaths are regenerated and the earlier simulation no longer counts.

### F-CAM-3 — Tool library, feeds and speeds

**Requires:** F-CAM-1

**Problem.** Novices cannot judge feeds and speeds, and choosing a replacement for a missing bit takes expertise (SRC-20#p27).

**Change.** HackCAD recommends a bit the space owns, says why in one line, and fills in safe numbers behind three plain words. When a bit is missing it shows what a substitute would do to the part.

**What it covers.**

- The tool library covers flat, ball, bull nose, V-bit, tapered ball, drill, countersink, surfacing and tap tools, and the upcut, downcut and compression variants, in inch and metric sizes (CM-5, Must).
- A space library lists the bits the space owns, with the shop name and drawer, and those are preferred (CM-5, Must).
- Each operation gets a recommended bit with a one-line reason (CM-5, Must).
- Feeds and speeds come from the tool, the material and the machine, as Gentle, Normal or Fast, with the numbers always shown and editable (CM-6, Must; UF-32, Should).
- When the right bit is missing, a substitute is offered with its consequence stated and the safe default marked (UF-33, Should).
- The job's tools can be renumbered after a substitution (UF-37, Could).

**Done when.**

- The T-track pocket recommends the 1/4 in flat upcut from drawer B3 and says why (SRC-20#p19, step 17) (UC-1).
- The fence scale's engraving recommends the 60° V-bit (SRC-20#p20, step 18) (UC-1).
- With no 82° countersink in the library, the countersink operation warns, offers the 90° V-bit and states that the screw head sits about 0.01 in proud when the screw hole's diameter is given; accepting it clears the warning (SRC-20#p21, step 19) (UC-2).
- Changing the preset changes the feed shown, and no preset ever exceeds the machine's maximum feed or spindle speed (UC-1).
- After a substitution leaves a gap in the tool numbers, renumbering makes them consecutive in the order they are used (SRC-20#p28) (UC-2).

**F-CAM-3.UC-1 — Accept a recommended bit**

**Actor:** Member reviewing an operation.

**Precondition:** The job has a material and a machine.

**Goal:** Choose a bit and feed without expert knowledge.

**Outcome:** The operation has a bit from the space's drawers and settings within the machine's limits.

**F-CAM-3.UC-2 — Deal with a missing bit**

**Actor:** Member whose operation needs a bit the space does not own.

**Precondition:** An operation has no suitable bit.

**Goal:** Decide between a substitute and adding the right bit.

**Outcome:** The operation has a bit, and the member knows the effect on the part.

### F-CAM-4 — Toolpath and stock simulation

**Requires:** F-CAM-2

**Problem.** A gouge, a rapid move through stock or a clamp in the way can break a bit, ruin the work or hurt someone. Members have no practical way to see these in G-code.

**Change.** The simulation is the preview for CAM. It removes stock from the real blank, lists what is wrong in plain words, and takes the member to the move that causes it.

**What it covers.**

- The whole job plays back as stock being removed, per operation and per setup, with a scrubber (CM-7, Must).
- The simulation finds gouges into the part, uncut material, rapid moves through stock, a tool that is too short, contact with workholding, and moves outside the machine's travel (CM-7, Must).
- Each finding leads to the exact move and its operation (SRC-16#p25, Must).
- A run time is estimated for every setup (CM-7, Must).
- Workholding is checked on the blank's real shape, with a warning for small contact, thin faces and rough faces (UF-43, Should).

**Done when.**

- The router table top simulates both setups with 0 warnings and shows a run time for each (SRC-20#p23, step 21) (UC-1).
- A job edited to cut 1 mm too deep reports a gouge, and selecting the finding shows the move and its operation (UC-2).
- Simulation plays at 60 frames a second on the minimum hardware (SRC-15#p56) (UC-1).
- The as-cast side plate in soft jaws on its rib side is reported to have enough contact (SRC-22#p14, step 12) (UC-3).
- After any change to the job, the earlier result no longer counts as a pass (UC-2).
- Every one of the six kinds of finding is raised by a job made to contain it, and none is raised by the corrected job (UC-2).

**F-CAM-4.UC-1 — Watch the job before running it**

**Actor:** Member with operations ready.

**Precondition:** Every operation has a toolpath.

**Goal:** See what the machine will do and how long it takes.

**Outcome:** The member has watched the cut, seen the run time, and has a clean result.

**F-CAM-4.UC-2 — Find and fix a problem**

**Actor:** Member whose simulation shows a finding.

**Precondition:** The simulation has at least one finding.

**Goal:** Understand and correct the cause.

**Outcome:** The finding is gone after the fix and a new simulation.

**F-CAM-4.UC-3 — Check the grip on an odd-shaped blank**

**Actor:** Member holding a casting in a vise.

**Precondition:** Workholding and the gripped face are chosen.

**Goal:** Know whether the blank is held well enough.

**Outcome:** Contact is confirmed, or a warning says which face is thin or rough.

### F-CAM-5 — Safe G-code posting

**Requires:** F-CAM-4

**Problem.** Wrong G-code can crash a machine or injure someone (SRC-15#p56). A first-time file that goes straight to cutting is a known problem (SRC-20#p27), and machines in the space change bits in different ways (SRC-31).

**Change.** HackCAD refuses to write G-code it has not checked, writes files that explain themselves, starts new members with a run in air, and treats each machine's bit changes as part of that machine's profile. When a profile is incomplete, it does not guess: it does not post.

**What it covers.**

- Output is generic RS-274 G-code, with differences between controllers kept in template files (CM-8, Must).
- Posting is blocked while the simulation shows a problem, is missing, or is out of date, and there is no way round the block (CM-8, Must).
- Every file starts with a readable summary of the tools, setup, stock, zero, units and flip (SRC-15#p56, Must).
- A dry run raises the whole job so that it cuts air, and is on by default for a member's first job on each machine (UF-34, Should).
- How a job is divided into files and how bits are changed follow the machine: one file per setup with the changes inside it, or one file per tool (SRC-31, Must).
- Around every bit change the tool is clear of the work, the spindle is stopped, and no tool length is carried over (SRC-31, Must).
- A one-page setup sheet goes with the files (SRC-20#p25, Must).

**Done when.**

- The router table top posts two files, one per setup, each headed with the stock, zero, tools and flip (SRC-20#p24, step 22) (UC-1).
- A job with any simulation finding writes no file and lists every reason with the operation it belongs to (UC-2).
- On a member's first job on a machine, the dry run is already on, and the posted tool never goes lower than 10 mm above the blank and its clamps (UC-1).
- A machine profile without its travel or its bit-change commands cannot be posted to, and the member is told which values are missing (UC-2).
- On a machine that changes bits during a job, each side is one file; on a machine that cannot, each bit is one file, numbered in running order (UC-3).
- The printed setup sheet shows both setups, the step order, the bits with their drawers, the zero, the flip direction and a safety check on one page (SRC-20#p25, step 23) (UC-1).
- The first run of every new kind of job is made in air at the space with a member present before anything is cut (SRC-29#p9) (UC-1).

**Note.** The Genmitsu is out of scope until the space has written its controller (SRC-32). Nothing here depends on it: it can be added later as a machine profile, without a change to HackCAD.

**F-CAM-5.UC-1 — Post a first job and run it in air**

**Actor:** Member with a clean simulation, at a machine for the first time.

**Precondition:** The machine's profile is complete; the job has no findings.

**Goal:** Get files that are safe to try.

**Outcome:** Dry-run files and a setup sheet are saved; the member sees the motion without cutting.

**F-CAM-5.UC-2 — Be stopped from posting an unsafe job**

**Actor:** Member whose job or machine profile has a problem.

**Precondition:** A finding exists, the simulation is old, or the profile is incomplete.

**Goal:** Learn what must be fixed.

**Outcome:** No file is written, and every reason is listed with where to fix it.

**F-CAM-5.UC-3 — Run a job with several bits**

**Actor:** Member using a machine with or without bit changes during a job.

**Precondition:** The job uses two or more bits.

**Goal:** Get files that match how this machine changes bits.

**Outcome:** The files are divided to suit the machine, and each change is made clear of the work with the spindle stopped.

### F-CAM-6 — Machine setup and air cut

**Requires:** F-CAM-5

**Problem.** Some machines, such as the space's older industrial CNC, have no known travel or limits (SRC-15#p56, SRC-15#p62). Guessing them is dangerous. Copper-clad is never perfectly flat, so a shallow cut goes too deep in one corner and misses another (SRC-19#p25).

**Change.** A guided setup asks for measured values, writes a harmless test file, and turns what the member saw into corrections. Uneven blanks are measured on a grid before cutting.

**What it covers.**

- A guided setup records travel, maximum feeds, spindle range, units, bit-change method, bitsetter and probe support (Should).
- A generated air-cut test (a square, a circle and a Z move, spindle off, raised 10 mm) confirms direction, scale and arcs (Should).
- A wrong direction or scale is corrected in the profile and tested again (Should).
- A confirmed profile can be saved for every member of the space (Should).
- A height map keeps a shallow cut even on a blank that is not flat, measured by a probe, or by a manual Z-touch routine when the machine has none (UF-63, Should).

**Done when.**

- A machine with a missing travel value cannot produce an air-cut test or a job, and the missing value is named (UC-1).
- When the member reports that X moved the wrong way, the next air-cut test moves X the other way and its circle still runs in the right direction (UC-1).
- A measured square far from its intended size is treated as a units mistake, not corrected by scaling (UC-1).
- A profile saved to the space library is offered to other members in their next job (UC-1).
- On a machine without a probe, height mapping walks the member through a manual Z-touch at each point of a 5 x 3 grid (SRC-19#p25, step 22) (UC-2).

**F-CAM-6.UC-1 — Set up a machine with unknown specifications**

**Actor:** Member or staff at an undocumented machine.

**Precondition:** The machine can be jogged and accepts G-code.

**Goal:** Get a profile that can be trusted.

**Outcome:** The profile holds measured limits, has passed an air-cut test and is shared with the space.

**F-CAM-6.UC-2 — Level a shallow cut**

**Actor:** Member about to mill a circuit board.

**Precondition:** A job with an isolation cut exists; the blank is fixed to the machine.

**Goal:** Keep the cut at an even depth.

**Outcome:** The isolation cut follows the measured surface.

### F-CAM-7 — Relief from depth maps

**Requires:** F-CAM-4

**Problem.** Reliefs take hours of machine time, and members only learn afterwards that the bit was too big for the detail (SRC-15#p55).

**Change.** An image or a sculpted model becomes a relief body. HackCAD proposes a roughing and a finishing cut, shows the result at the bit's true resolution, and marks what will be lost.

**What it covers.**

- A grayscale image becomes a height field with a width, maximum depth, base thickness, choice of which shade is high, and smoothing (CM-3, Must).
- A depth map can be made from any HackCAD model or imported mesh (CM-3, Must).
- The relief is a body: it can be trimmed by a sketch, combined with a pocket, or placed on a curved panel (SRC-15#p55, Must).
- A relief is roughed with a flat bit and finished with a ball or tapered ball nose (CM-4, Must).
- Detail finer than the finishing bit can reach is shown before any cutting (SRC-16#p25, Must).

**Done when.**

- A 16-bit image gives a smooth relief at the chosen width and depth, and swapping the high shade turns it inside out (UC-1).
- A Blender sculpt imported as a mesh can be carved without remodelling it (UC-2).
- A 300 x 300 mm relief at 0.1 mm resolution calculates in under 60 s, in the background, and can be cancelled (SRC-15#p56) (UC-1).
- Places the finishing bit cannot reach are marked on the preview, and a smaller bit is offered (UC-1).

**Note.** Relief carving is the third item to be cut if time runs short (SRC-29#p9).

**F-CAM-7.UC-1 — Carve a relief from a picture**

**Actor:** Member with a grayscale image.

**Precondition:** A job or a blank exists.

**Goal:** Turn the image into a carving.

**Outcome:** Roughing and finishing cuts exist and the member has seen the carved result and lost detail.

**F-CAM-7.UC-2 — Carve a sculpted model**

**Actor:** Member with a mesh from Blender.

**Precondition:** The mesh is imported as a reference.

**Goal:** Carve an organic shape.

**Outcome:** A depth map made from the mesh drives the same relief cuts.

### F-CAM-8 — PCB isolation milling

**Requires:** F-CAM-5

**Problem.** Milling a board needs isolation, drilling, a flip and an outline in the right order and register. One missed gap leaves a short (SRC-16#p26).

**Change.** One action makes the whole sequence from the board itself. HackCAD keeps the outline for last so the board stays held, marks gaps the bit cannot cut, and keeps the job linked to the board.

**What it covers.**

- Isolation, drilling and outline cuts are made from copper layers, with imported SVG or DXF layers accepted as a fallback (EL-3, Must).
- Isolation width follows from the V-bit, its depth, the number of passes and their overlap (SRC-16#p26, Must).
- Each hole size has its own drilling pass, and the board outline is cut last with tabs (SRC-21#p14, step 12, Must).
- A double-sided board uses a flipped setup with registration pins (EL-3, Must).
- One action turns a board designed in HackCAD into a ready job that follows later edits to the board (SRC-16#p26, Must).
- Gaps too narrow for the bit are marked on the board, and traces of different nets that touch stop the job from being posted (SRC-16#p26, SRC-15#p32, Must).

**Done when.**

- The night-light board gives four operations in this order: isolation, 0.9 mm drills, 1.0 mm drills, outline (SRC-21#p14, step 12) (UC-1).
- The double-sided handheld board gives two setups with registration pins that simulate with 0 warnings and post one file per side on a machine whose profile is Ready and that can change tools during a job (SRC-19#p25, step 22) (UC-2).
- A gap narrower than the bit's cut is marked on the board with both widths, and a finer bit is offered (UC-1).
- Moving a trace after the job is made updates the isolation cut and requires a new simulation (UC-1).
- The same board imported as SVG or DXF copper layers gives the same cuts (UC-3).

**F-CAM-8.UC-1 — Mill a single-sided board**

**Actor:** Member with a finished board design.

**Precondition:** The board has copper, holes and an outline.

**Goal:** Get a board-milling job in one action.

**Outcome:** Isolation, drill and outline cuts exist and simulate cleanly.

**F-CAM-8.UC-2 — Mill a double-sided board**

**Actor:** Member with copper on both sides.

**Precondition:** The board has two copper layers.

**Goal:** Keep both sides in register.

**Outcome:** Two setups share pins, with one file per side.

**F-CAM-8.UC-3 — Mill a board from another program**

**Actor:** Member with copper layers as SVG or DXF.

**Precondition:** Layer files for copper, holes and outline exist.

**Goal:** Mill a board not designed in HackCAD.

**Outcome:** The same job is made from the imported layers.

## Revision history

| Version | Date | Change |
|---|---|---|
| 0.12.4 | 2026-12-30 | #402 audit: preset factors, missing chip loads and the countersink's effect made measurable as built |
| 0.12.1 | 2026-12-25 | AC4 measurable: what counts as enough contact in the vise (#354) |
| 0.11.2 | 2026-12-22 | definition audit 10: measurable bars, built behaviour of #55 #57 #61 #64 #67 #71 #115 #136, missing requires (#320) |
| 0.3.2 | 2026-12-14 | original wording restored: the audit's measure could not be met by an ordinary image, or was weaker than the intent (#146) |
| 0.3.1 | 2026-12-14 | Measurable acceptance criteria for F-TYPE-2 AC3, F-VIEW-6 AC1, F-CAM-7 AC1; F-FEAT-1 requires F-SKT-1 (audit, #146); Prose of F-VIEW-6 and F-CAM-7 follows the measurable AC1 (audit, #146) |
| 0.3.0 | 2026-12-14 | The Genmitsu is out of scope until its controller exists (SRC-32) |
| 0.2.0 | 2026-12-14 | Page created |
| 0.12.1 | 2026-12-25 | AC4 measurable: what counts as enough contact in the vise (#354) |
| 0.11.2 | 2026-12-22 | definition audit 10: measurable bars, built behaviour of #55 #57 #61 #64 #67 #71 #115 #136, missing requires (#320) |
| 0.3.2 | 2026-12-14 | original wording restored: the audit's measure could not be met by an ordinary image, or was weaker than the intent (#146) |
| 0.3.1 | 2026-12-14 | Measurable acceptance criteria for F-TYPE-2 AC3, F-VIEW-6 AC1, F-CAM-7 AC1; F-FEAT-1 requires F-SKT-1 (audit, #146); Prose of F-VIEW-6 and F-CAM-7 follows the measurable AC1 (audit, #146) |
| 0.3.0 | 2026-12-14 | The Genmitsu is out of scope until its controller exists (SRC-32) |
| 0.2.0 | 2026-12-14 | Page created |
