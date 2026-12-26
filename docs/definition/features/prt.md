---
title: "Features: 3D printing"
def_version: 0.12.1
status: draft
updated: 2026-12-25
page_id: FEAT.PRT
---

# Features: 3D printing

### F-PRT-1 — Printer profiles, clearances, bed check

**Requires:** F-PRM-2

**Problem.** A beginner cannot know that a bed is 250 mm wide or that a hole must be 0.2 mm bigger than the pin. They learn it from a failed print.

**Change.** HackCAD knows the printer. The member picks one, and its build volume, filament slots and clearances are used everywhere: parts that are too big are flagged as they grow, and fits read the printer's own gaps. Version 1 ships the Prusa MK4 and the Bambu P1S with AMS. Clearances come as three plain choices (Tight for press fits, Normal for sliding fits, Loose for hinges printed in place) and can be tuned for each printer.

**F-PRT-1.UC-1 — Choose the printer I will use**

**Actor:** a member designing a printed part. **Precondition:** a project is open.

**Goal:** design for the printer they will really use.

**Outcome:** the project records the printer; its bed, filament slots and clearances apply to every check and fit in the project.

**F-PRT-1.UC-2 — Find out early that a part is too big**

**Actor:** a member whose part is growing. **Precondition:** a printer is chosen.

**Goal:** know whether the part can be printed in one piece before finishing it.

**Outcome:** the part is reported as fitting, or as too big with the direction and the excess, at the moment it happens.

### F-PRT-2 — Colour and filament slot per body and face

**Requires:** F-FEAT-1

**Problem.** A multicolour printer can print up to four filaments at once, but the colours usually live in the slicer project, away from the design. Change the model, and the colouring has to be done again.

**Change.** Colour becomes part of the model. Each body has a filament slot; a face can have its own, so embossed text can be black on a silver body without being a separate part. The member lists what is loaded in the printer's slots, colours bodies by dragging a filament on them or picking a swatch, and sees roughly how many grams of each filament the project needs.

**F-PRT-2.UC-1 — Colour a multicolour print**

**Actor:** a member with a multi-slot printer. **Precondition:** the parts are modelled and a printer is chosen.

**Goal:** decide which part, and which detail, prints in which filament.

**Outcome:** every body and chosen face has a slot; the choice is stored with the model and reaches the slicer unchanged.

### F-PRT-3 — Print prep: orient, supports, plate packing

**Requires:** F-PRT-1, F-PRT-2

**Problem.** How a part lies on the bed decides whether it needs supports, how smooth it looks and where it can break. New members do not know this, and members printing a set of parts spend time dragging copies around in the slicer.

**Change.** HackCAD lays each body flat side down, and shows the alternatives side by side with their finish and supports so the member learns why. Overhangs steeper than 45° turn red before anything is exported. Packing fills the bed with the right number of each part, starts a new plate when one is full, and keeps different materials apart. The slicer still makes the supports and the toolpaths.

**F-PRT-3.UC-1 — Lay a part down so it prints well**

**Actor:** a member about to print. **Precondition:** the body fits the chosen printer.

**Goal:** the best side down, with as little support as possible.

**Outcome:** each body has a chosen orientation, and the member knows where support will be needed.

**F-PRT-3.UC-2 — Fill the plates with a set of parts**

**Actor:** a member printing several parts or sizes. **Precondition:** bodies or variants with quantities exist.

**Goal:** every copy on a plate, with as few plates as practical.

**Outcome:** plates that can be printed one after the other, each with one material group.

## Revision history

| Version | Date | Change |
|---|---|---|
| 0.12.1 | 2026-12-25 | AC4 measurable: how the grams are estimated (#354) |
| 0.11.1 | 2026-12-21 | as built: printer profiles and bed check (#48), STL export sheet (#51), STEP exchange, mesh references and damaged stored shapes (#53, #306); criteria made measurable (#307) |
| 0.2.0 | 2026-12-14 | Page created |
| 0.11.1 | 2026-12-21 | as built: printer profiles and bed check (#48), STL export sheet (#51), STEP exchange, mesh references and damaged stored shapes (#53, #306); criteria made measurable (#307) |
| 0.2.0 | 2026-12-14 | Page created |
