---
id: A-LIB-1
title: Component library
status: active
version: 0.2.0
rev: 0
page: ARCH.1
slot: elements
order: 10
level: component
realizes: [F-LIB-1, F-LIB-2, F-LIB-3, F-WOOD-1, F-MACH-1, F-ELEC-9]
hash: 286d9f33f465
---

P1: provides: search and shelves — items by name, tag, category and project type
P2: provides: `insert(template, size, mode, target)` — a command that adds a snapshot and an instance
P3: provides: connectors — named frames for snapping and joint suggestions
P4: provides: footprints — the cut a part makes in its host
P5: provides: publish — turn a part into a template with chosen parameters exposed and the rest locked
P6: provides: stock items — lumber, sheet, bar and tube with nominal and actual sizes
U1: uses A-DOC-1 — inserts through commands
U2: uses A-EVAL-1 — builds a template at a chosen size and applies footprints
U3: uses A-FILE-1 — reads template files and stores snapshots in the project
U4: uses A-PROF-1 — shelves per project type and the space library folder
K1: A template MUST hold data only; a file that contains anything executable is refused
K2: The project MUST open with all its library parts when the library folder cannot be reached
K3: The built-in library MUST be read-only
K4: Every built-in item MUST name the source of its dimensions
<!-- file: prose.md -->
Gives every project the same parts: fasteners, motors, bearings, boards, lumber, sheet goods and metal stock. A library item is itself a parametric HackCAD part with a size table, named connectors for snapping, a footprint (what it cuts into a host) and metadata such as its dimension source, so one mechanism serves built-in parts, gears and members' own templates (SRC-15#p48, SRC-15#p50-51).

There are three shelves of origin: the built-in library, read-only and updated with releases; the space library on a shared drive, curated by an admin; and the user's own. Inserting a part copies a snapshot of the template into the project, so the project opens without a network.

A part is inserted as a Reference (a ghost, left out of the bill of materials and exports), a Part (a real body) or a Footprint (a real part that also cuts the host). Connectors found under the pointer drive the snap and the proposed joint.
