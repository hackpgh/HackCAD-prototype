**Problem.** Prints fail because of holes in the mesh, the wrong scale or facets that are too coarse, and members find out only in the slicer or on the printer.

**Change.** Bodies, parts or whole assemblies export as STL, with one file per body by default or everything merged. Quality is Draft, Normal or Fine, with the triangle count and file size shown before saving. The file can be in millimetres or inches. Every body is checked to be closed before it is written, reference parts are left out, and a body too large for the chosen printer is reported with a way to split it. Files are saved beside the project and named after their bodies.

**Done when.** A 20 mm cube gives a closed mesh of 12 triangles and 8,000 mm³; three bodies give three named files; every tutorial model exports as a closed mesh; and a body that overflows the bed is reported first.
