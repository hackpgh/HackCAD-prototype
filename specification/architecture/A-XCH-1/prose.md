Reads and writes every file format except HackCAD's own. Each exporter is a pure function `export(shapes or sheet, options) -> bytes`, so each format is tested without the user interface by parsing what it wrote (SRC-15#p51).

It writes STL, 3MF with colours and plates (through lib3mf), STEP, DXF (R12 and 2000), SVG, PDF and CSV; it reads STEP, meshes (STL, OBJ, 3MF) as reference bodies, and SVG and DXF as sketch geometry. HackCAD has its own DXF, SVG and PDF writers so that arcs stay arcs, sizes are true, and layers and colours follow the operation. The 0.01 mm limit on scale is assumed.

Two checks run before any 2D file is written, because they cause most real failures: segments are joined within 0.001 mm, and open loops are reported (SRC-15#p52).
