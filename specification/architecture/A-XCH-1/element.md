---
id: A-XCH-1
title: Importers and exporters
status: active
version: pending
rev: 5
page: ARCH.1
slot: elements
order: 11
level: component
realizes: [F-XCH-1, F-XCH-2, F-XCH-3, F-XCH-4, F-FEAT-11]
hash: d3e327152a88
refs: [A-DRW-1, A-KERN-1, A-PRT-1]
---

P1: provides: mesh export — STL and 3MF from tessellated bodies with colours, slots and plates
P2: provides: solid exchange — STEP in and out
P3: provides: flat export — DXF, SVG and PDF from faces, sketches, sheets and layers
P4: provides: table export — CSV from named columns and rows
P5: provides: import — STEP as parts or references, and STL, OBJ and 3MF meshes as reference bodies, as the arguments of one command with the geometry in it; SVG and DXF as curves with their layers; PNG and TIFF pictures as depth pictures with up to 16 bits, read by HackCAD's own readers with the size checked first, and depth pictures out as PNG with 16 bits
P6: provides: pre-export check — open loops, unit and size problems
P7: provides: export by process — the bodies that are made, grouped by how they are made; each group has a maker for its files, and one without a maker is listed and not written
U1: uses A-KERN-1 — tessellation, STEP and face outlines
U2: uses A-DRW-1 — sheets as flat graphics
U3: uses A-PRT-1 — plates, placement and filament slots for 3MF
K1: An exporter MUST NOT change the document, read the clock or write to disk; it returns bytes, and a writer that knows no format puts the files of one export on the disk, all or none
K2: The same input and options MUST give the same bytes
K3: Flat exports MUST be at true scale: DXF sets `$INSUNITS`, SVG sets width and height in mm, and a 100 mm line measures 100 mm within 0.01 mm
K4: Circles and arcs MUST be written to DXF and SVG as true arcs, not as line segments
K5: A contour that is open by more than 0.001 mm MUST be reported before the file is written
K6: A file to import is untrusted: a shell MUST read it in a process of its own, so that a file that breaks the kernel's reader ends that process and not the app
