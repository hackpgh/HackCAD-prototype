**Problem.** Members have years of parts in Fusion and sculpted shapes in Blender. Leaving those behind would keep them from changing tools.

**Change.** STEP parts and assemblies can be brought in and sent out with exact geometry, names and positions, at true size whatever units the file uses. An imported body can be cut, filleted and extended like any other, but the history of how it was made is not in a STEP file, so it arrives as a single step. STL, OBJ and 3MF meshes come in as references: members fit precise parts around them, and they are never exported or listed as something to make. A file that cannot be read changes nothing and gives the reason.

**Done when.** A part sent out and brought back has the same volume (within 0.001 %, assumed) and number of faces; an inch file is the right size in a millimetre project; an assembly keeps its names and positions; and a mesh reference never appears in an export or parts list.
