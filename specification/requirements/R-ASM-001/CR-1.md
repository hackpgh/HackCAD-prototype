---
id: R-ASM-001.CR-1
target: R-ASM-001
kind: correction
version: pending
date: 2026-12-28
issue: "#102"
summary: "as built (#102): the sources are parts of the project and sub-assemblies, the size is that of the part; boards and files of other projects cannot be placed yet"
from: 03b4e9038da2
to: 595b4e904917
---

## Clauses

@ C1 edit
~ A-ASM-1 MUST store an instance as a source reference [-(part,-]{+(a+} [-library-]{+part+} [-component,-]{+of+} [-board,-]{+the+} [-linked-]{+project,+} [-file-]{+also one that came from the library,+} or{+ a+} sub-assembly), a position and rotation, [-a size choice where the source has one, -]its insert mode and its [-name.-]{+name; its size is that of the part.+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-- The assembly solver must store an instance as a source reference (part, library component, board, linked file or sub-assembly), a position and rotation, a size choice where the source has one, its insert mode and its name.
+- The assembly solver must store an instance as a source reference (a part of the project, also one that came from the library, or a sub-assembly), a position and rotation, its insert mode and its name. Its size is that of the part: another size is another part, so that every mesh is there once. A board or a file of another project cannot be placed yet; an instance of one is kept and reported as missing.
 - The assembly solver must show a change to the source in all of its instances after the next rebuild, with their positions unchanged.
```
