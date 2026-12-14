**Requirement.** If the part or edge behind a projected line disappears, the line stays where it was. It is drawn in grey dashes with a broken-link mark, and the hint bar says "1 projected edge lost its source". Everything measured from it still holds.

There are two repairs. Pick a new source links it to another edge, and keeps the rules on it when the new edge is of the same kind. Break link makes it an ordinary line, locked where it is.

**Rationale.** Swapping a motor for another model must not tear a sketch apart. Keeping the last position gives the member something to repair.

**Verification.** The source is deleted, and each of the two repairs leaves the sketch `defined`.

- TC-1 (Qt Test): The motor is deleted.
- TC-2 (GoogleTest): Pick a new source.
- TC-3 (GoogleTest): Break the link.
