**Requirement.** Use here ▸ Linked places a sketch like a copy, but the lines stay those of the source. A chain chip names the source and leads to it. The instance itself cannot be edited, only moved, turned or mirrored, with Place again… in its menu.

Double-clicking it opens the source, under a banner such as "Changes affect 3 parts", which counts the parts that hold a linked instance. After Finish sketch, all of them rebuild. Unlink turns an instance into an ordinary copy in the same place, so nothing changes at that moment and it can then go its own way. If the source is broken, the instances keep their last good shape and say so.

**Rationale.** UF-89. Saying how many parts will change before the edit is what makes a link safe. SRC-28 made Linked the default for sketches from another part; the later documents let the member choose each time, and so does this.

**Verification.** One hole pattern is linked into three parts, changed, and unlinked in one of them.

- TC-1 (Qt Test): Three parts at once.
- TC-2 (Qt Test): Look, do not touch.
- TC-3 (GoogleTest): Unlink.
- TC-4 (GoogleTest): A broken source.
