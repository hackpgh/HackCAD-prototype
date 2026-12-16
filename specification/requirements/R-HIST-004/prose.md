**Requirement.** Each face is named after its origin: the step that made it, the sketch line or other element it came from, and its role in that step. `extrude-7/line-3/side` is the side face that step extrude-7 drew from line-3. Names use only IDs that are unique in the document and never reused; renaming a step or moving it in the history does not change them. Kernel numbers, memory order and coordinates never appear in a name.

An edge is named by the faces on both sides of it, and a corner by the faces that meet there. A face that is only trimmed, extended or moved keeps its name. When a cut divides a face, all pieces keep the name and are told apart by their neighbours. When two faces become one, the result answers to both names. Copies made by a pattern or a mirror carry the copying step and the position in front of the original name. If two elements still have the same name, they get a number and are marked weak; a weak name is never trusted by itself (R-HIST-005). The number follows the places of the elements, the lowest first, because the order of the kernel would differ between systems.

An element made from another one, as the round along an edge, has the name of that edge as the reference stores it: `fillet-2/(extrude-1/line-3/side+extrude-1/region(…)/end)/round`. Names of names would double with every step, so a list of more than 256 characters is replaced by its checksum. An edge where a round face meets itself has no name, since nobody can choose it.

Roles per step type:

| Step | Made from | Roles |
|---|---|---|
| Extrude, push-pull | sketch curve; region (sorted IDs of its outline when it was chosen) | side; start, end |
| Revolve | sketch curve; region | side; start, end (under 360°) |
| Sweep, edge profile | profile curve and path segment | side; start, end |
| Loft | pair of profile curves | side; start, end |
| Fillet, chamfer | name of the edge; name of the corner | round or bevel; corner |
| Shell | name of the outer face | inner, rim; liner-outer, liner-inner, rib |
| Draft | — | faces keep their names |
| Hole | hole position ID | bore, head, bottom, cone |
| Thread, modelled | hole or face name | flank, crest, root |
| Split | name of the plane or face | cut; pin, dovetail or boss with number |
| Combine | — | faces keep their names |
| Text and artwork | outline ID | side, top |
| Library footprint | insert ID and element ID in the library part | as in the library part |

The document stores the version of this scheme. If the scheme changes, old names are migrated when the file is opened.

**Rationale.** Open CASCADE builds a new shape on every rebuild and numbers its faces in the order of an internal traversal, so a stored number points at another face after an edit. This is the known weakness of FreeCAD, and experience there shows two further traps that the clauses address: step types that return no names at all (C9), and names that depend on the order in which the kernel reports pieces (C3). Readable names make failures in the corpus easy to diagnose. The sources give the path form and ask for it from the first day (SRC-15#p45, SRC-15#p61).

**Verification.** For each step type a small part is built, an earlier value is changed, and the names are compared. The same names must come out on macOS, Linux and Windows.
