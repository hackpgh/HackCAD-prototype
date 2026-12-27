---
title: "Features: Component library"
def_version: 0.12.3
status: draft
updated: 2026-12-27
page_id: FEAT.LIB
---

# Features: Component library

### F-LIB-1 — Built-in library and templates

**Requires:** F-TYPE-2, F-TYPE-3, F-PRM-2

**Problem.** Members redraw the same NEMA 17 motor, M3 screw and ESP32 board from datasheets in every project, and each copy has its own mistakes.

**Change.** HackCAD ships with a library of real parts. Each part has a list of sizes, a few settings, named attachment points, the shape it cuts into its neighbour, and the source of its dimensions. The shelves follow the project type and tool sets, and search covers everything. Router bases are listed by model, and a helper turns a few measurements into a usable plate when a model is missing.

**F-LIB-1.UC-1 — Find and size a library part**

**Actor:** any member.

**Precondition:** a project is open.

**Goal:** get a real part of the right size into the project.

**Outcome:** the part is in the model at its true size, with its settings linked to the project's parameters where wanted.

**F-LIB-1.UC-2 — Use a router base, listed or measured**

**Actor:** a woodworker building a router table.

**Precondition:** the member knows the router model, or has the plate and callipers.

**Goal:** the right hole pattern for that router.

**Outcome:** the pattern is available in the project and can be used again.

### F-LIB-2 — Insert as Reference, Part or Footprint

**Requires:** F-LIB-1, F-FEAT-5, F-FEAT-6, F-FEAT-8

**Problem.** Placing a motor means modelling the motor, its bore and its four holes, and moving five things when the motor moves.

**Change.** A library part is inserted in one of three ways. A reference is a ghost to design around. A part belongs to the project and to its parts list. A footprint also cuts its holes, pockets or slots into whatever it sits on, and the cut follows the part. Parts snap to matching geometry and propose how they join, so members rarely type positions. Machines of the space can be inserted with their travel, to check that a stand clears them.

**F-LIB-2.UC-1 — Insert a part that cuts its own holes**

**Actor:** any member.

**Precondition:** a body with a face to mount on.

**Goal:** the part in place and the host ready for it.

**Outcome:** the part is joined to the host and the host has the holes; both follow later changes.

**F-LIB-2.UC-2 — Design around something that will not be made**

**Actor:** a member fitting a stand or a case around existing hardware.

**Precondition:** the hardware is in the library or can be described as a box.

**Goal:** check space and clearance without it entering the parts list.

**Outcome:** the hardware is visible as a reference and is never exported or listed.

### F-LIB-3 — Publishing, sample gallery, space library

**Requires:** F-LIB-1, F-APP-1, F-PRM-1

**Problem.** Every makerspace reinvents the same bins, brackets and cases, because members' files stay on their own computers.

**Change.** A part can be published with a chosen set of open settings and the rest locked, to the member's own library or to the space's library on the network drive. What is published there is on the shelf at once, since most spaces simply share a network folder. A space that wants control can turn approval on; an admin then approves what others see. Whole projects can be published as samples on the start screen. Shared parts show their owner, and others can suggest changes. Nothing shared can contain program code, and projects keep a copy of what they use, so they work offline.

**F-LIB-3.UC-1 — Publish a part for the space**

**Actor:** a member with a finished parametric part.

**Precondition:** the part has parameters.

**Goal:** let others use the part at their own sizes without breaking it.

**Outcome:** the part, after approval if the space asks for it, is on a shared shelf with its open settings, its picture and its owner.

**F-LIB-3.UC-2 — Publish a sample project**

**Actor:** a member with a finished project.

**Precondition:** the project is saved.

**Goal:** give others a working starting point.

**Outcome:** the project is in the gallery; opening it gives a new project and leaves the sample unchanged.

**F-LIB-3.UC-3 — Suggest a change to someone's part**

**Actor:** a member who found a better size or a mistake.

**Precondition:** the part is on a shared shelf.

**Goal:** tell the owner without changing the part for others.

**Outcome:** the owner sees the suggestion with its author and reason.

## Revision history

| Version | Date | Change |
|---|---|---|
| 0.12.3 | 2026-12-27 | definition audit (#371): a reference part's single-body export, as F-FAB-1 says |
| 0.12.1 | 2026-12-25 | AC6 measurable, AC8 from the built footprint; requires the fits a footprint cuts with (#354); AC7: the start screen with the space drive unreachable (SRC-45), as built (#354) |
| 0.12.0 | 2026-12-25 | approval for the space library is off until a space turns it on, in Settings (#341, SRC-45) |
| 0.11.2 | 2026-12-22 | definition audit 10: measurable bars, built behaviour of #55 #57 #61 #64 #67 #71 #115 #136, missing requires (#320) |
| 0.2.0 | 2026-12-14 | Page created |
| 0.12.1 | 2026-12-25 | AC6 measurable, AC8 from the built footprint; requires the fits a footprint cuts with (#354); AC7: the start screen with the space drive unreachable (SRC-45), as built (#354) |
| 0.12.0 | 2026-12-25 | approval for the space library is off until a space turns it on, in Settings (#341, SRC-45) |
| 0.11.2 | 2026-12-22 | definition audit 10: measurable bars, built behaviour of #55 #57 #61 #64 #67 #71 #115 #136, missing requires (#320) |
| 0.2.0 | 2026-12-14 | Page created |
