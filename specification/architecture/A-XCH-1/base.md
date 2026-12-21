---
id: A-XCH-1
title: Importers and exporters
status: active
version: 0.2.0
rev: 0
page: ARCH.1
slot: elements
order: 11
level: component
realizes: [F-XCH-1, F-XCH-2, F-XCH-3, F-XCH-4, F-FEAT-11]
hash: cf6b29d04d0d
---

P1: provides: mesh export — STL and 3MF from tessellated bodies with colours, slots and plates
P2: provides: solid exchange — STEP in and out
P3: provides: flat export — DXF, SVG and PDF from faces, sketches, sheets and layers
P4: provides: table export — CSV from named columns and rows
P5: provides: import — meshes as reference bodies; SVG and DXF as curves with their layers
P6: provides: pre-export check — open loops, unit and size problems
U1: uses A-KERN-1 — tessellation, STEP and face outlines
U2: uses A-DRW-1 — sheets as flat graphics
U3: uses A-PRT-1 — plates, placement and filament slots for 3MF
K1: An exporter MUST NOT change the document, read the clock or write to disk; it returns bytes
K2: The same input and options MUST give the same bytes
K3: Flat exports MUST be at true scale: DXF sets `$INSUNITS`, SVG sets width and height in mm, and a 100 mm line measures 100 mm within 0.01 mm
K4: Circles and arcs MUST be written to DXF and SVG as true arcs, not as line segments
K5: A contour that is open by more than 0.001 mm MUST be reported before the file is written
<!-- file: prose.md -->
Reads and writes every file format except HackCAD's own. Each exporter is a pure function `export(shapes or sheet, options) -> bytes`, so each format is tested without the user interface by parsing what it wrote (SRC-15#p51).

It writes STL, 3MF with colours and plates (through lib3mf), STEP, DXF (R12 and 2000), SVG, PDF and CSV; it reads STEP, meshes (STL, OBJ, 3MF) as reference bodies, and SVG and DXF as sketch geometry. HackCAD has its own DXF, SVG and PDF writers so that arcs stay arcs, sizes are true, and layers and colours follow the operation. The 0.01 mm limit on scale is assumed.

Two checks run before any 2D file is written, because they cause most real failures: segments are joined within 0.001 mm, and open loops are reported (SRC-15#p52).
