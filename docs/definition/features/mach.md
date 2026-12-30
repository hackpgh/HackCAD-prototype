---
title: "Features: Machining and casting"
def_version: 0.12.4
status: draft
updated: 2026-12-30
page_id: FEAT.MACH
---

# Features: Machining and casting

### F-MACH-1 — Metal stock library

**Requires:** F-WOOD-1

**Problem.** Machinists start from what is on the rack: a bar, a plate, a tube. A model that starts from nothing often ends in a size that has to be milled down from something much larger.

**Change.** Metal stock is a shelf in the library, like lumber: flat bar, plate, round, square, tube and angle, in inch and metric sizes and in the alloys that the sources sell them in. The member drags one in, sets its length, and works from there. The part knows what it is made of, which the drawing and the CNC job use later.

**F-MACH-1.UC-1 — Start a bracket from a bar**

**Actor:** a machinist. **Precondition:** a project is open.

**Goal:** design from metal that can be bought.

**Outcome:** a part with a stock size and an alloy.

### F-MACH-2 — Tolerances and ISO 286 fits

**Requires:** F-SKT-8, F-FEAT-5

**Problem.** Two parts drawn at 22 mm might fall together or need a hammer. Machinists write how far each size may be off, and there is a standard code for the usual fits. Beginners know neither.

**Change.** Any length or angle dimension can have a tolerance: plus and minus, or an upper and a lower limit. For a hole or a shaft, the member picks what the parts should do (slide, locate, press) and HackCAD gives the ISO 286 code and the limits for that size. The model keeps its plain size; the tolerance travels with the dimension to the drawing and to the CNC job.

**F-MACH-2.UC-1 — Say how exact a size must be**

**Actor:** a machinist, or a beginner with a bearing. **Precondition:** a dimension or a hole exists.

**Goal:** parts that go together as intended.

**Outcome:** the dimension has limits, from a code or typed, that the shop can measure.

### F-MACH-3 — Hole wizard with thread standards

**Requires:** F-FEAT-5, F-DRW-3

**Problem.** Drill too small and the tap breaks; too large and the thread strips. The right number is on a chart by the drill press, not in the design.

**Change.** The hole tool has the charts built in. Pick the thread, or the screw that goes through, and the drill, counterbore and countersink sizes are filled in and shown. Metric, UNC and UNF threads are covered. The drawing then knows everything about the hole.

**F-MACH-3.UC-1 — Make holes for real screws**

**Actor:** a member drilling a plate. **Precondition:** a flat face exists.

**Goal:** holes that take the screws they have.

**Outcome:** holes with the standard sizes, ready for drawing and CNC.

### F-MACH-4 — Mark as machined

**Requires:** F-FEAT-1

**Problem.** A casting is rough all over; a bracket is fine as sawn except where the bearing sits. The shop has to be told which faces matter.

**Change.** Select the faces, mark them as machined and say how smooth they must be. They get a pale green tint and a small finish symbol. The mark is used later: castings get extra metal there, the CNC job knows what to cut, and the drawing shows the symbol.

**F-MACH-4.UC-1 — Mark the faces that get machined**

**Actor:** a machinist. **Precondition:** the finished part is modelled.

**Goal:** say once which faces are cut, and how smoothly.

**Outcome:** marked faces that later steps read.

### F-MACH-5 — Casting patterns

**Requires:** F-MACH-4, F-FEAT-4, F-FAB-1, F-DRW-4

**Problem.** To cast a part you press a pattern into sand. The pattern must be bigger than the part, because metal shrinks; tapered, so that it lifts out; and thicker where the part will be machined. Made as a separate model, it is wrong as soon as the part changes.

**Change.** HackCAD makes the pattern from the finished part and keeps three states: Finished, Pattern and As-cast. Only the finished part is edited; the others follow. Draft, machining allowance and shrinkage are added step by step, each with a reason and a sensible value. Small holes are left to be drilled. This is the lowest priority of the machining features.

**F-MACH-5.UC-1 — Make a pattern to cast my part**

**Actor:** a member with access to the foundry. **Precondition:** the finished part has its machined faces marked.

**Goal:** a pattern that leaves the sand cleanly and gives a casting that can be machined to size.

**Outcome:** a printable pattern, the as-cast shape for the CNC job, and an unchanged finished part.

**F-MACH-5.UC-2 — Use one pattern for two sides**

**Actor:** the same member. **Precondition:** the part is needed on the left and on the right.

**Goal:** make as few patterns as possible.

**Outcome:** the member knows that a turned copy shares the pattern and a mirrored one does not.

## Revision history

| Version | Date | Change |
|---|---|---|
| 0.12.4 | 2026-12-30 | #402 audit: the thread sizes that the app holds, as built; #402 audit: the finishes a machined mark can have, as built; #402 audit: which dimensions take a tolerance and which fits are held, as built; #402 audit: how many metal sizes and which alloys, as built |
| 0.2.0 | 2026-12-14 | Page created |
| 0.2.0 | 2026-12-14 | Page created |
