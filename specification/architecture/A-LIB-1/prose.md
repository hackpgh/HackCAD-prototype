Gives every project the same parts: fasteners, motors, bearings, boards, lumber, sheet goods and metal stock. A library item is itself a parametric HackCAD part with a size table, named connectors for snapping, a footprint (what it cuts into a host) and metadata such as its dimension source, so one mechanism serves built-in parts, gears and members' own templates (SRC-15#p48, SRC-15#p50-51).

There are three shelves of origin: the built-in library, read-only and updated with releases; the space library on a shared drive, curated by an admin; and the user's own. Inserting a part copies a snapshot of the template into the project, so the project opens without a network.

A part is inserted as a Reference (a ghost, left out of the bill of materials and exports), a Part (a real body) or a Footprint (a real part that also cuts the host). Connectors found under the pointer drive the snap and the proposed joint.

The same component reads and writes the space folder and turns a part into a shape for a sketch, so the window holds no rule about either.

A text that is about to be saved, sent or published is read in one place, `space_files::sendable_part()` (`space_files.h`, #357): it reads the part and then refuses what may not be put in a library, so that what may be sent is stated once.

**Electronic parts.** A library file may have the member `electronic` (`src/core/library/electronic.h`, #116): what a circuit board needs to know of the part. The project keeps the same file, so pads and bodies stay as they were when the library changes. The word footprint means two things here: what a part cuts into its host, and the pads of an electronic part. The code calls the second pads.

**Stock.** Lumber, sheet goods and metal are entries of data, not parametric parts (`src/core/stock/library.h`, #73, #84): a table in `data/stock`, then the files in `stock` of the space folder and of the member's own, each replacing only what it names. The space folder is read on a thread of its own for at most two seconds, with a local copy to fall back on.
