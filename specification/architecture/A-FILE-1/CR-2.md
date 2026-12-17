---
id: A-FILE-1.CR-2
target: A-FILE-1
kind: correction
version: 0.10.15
date: 2026-12-16
issue: "#178"
summary: "as built (#178): audit of the specification against the code at cdc21fa8; clauses, tests and prose of the card, naming, rebuild, dimension, files and shell as built"
from: 28c57140a5d2
to: 17728b311bd9
---

## Clauses

@ P6 insert after P5
+ provides: the version of the rules for names (`naming` in the manifest) and the step that turns the stored names of an older rule into those of this one, for the document and for each line of the journal
@ K7 insert after K6
+ An older file MUST open with every reference whole: a file of format version 1 gains the rules of version 2 on opening, and its stored names are upgraded step by step

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -7 +7,3 @@
 The sources name no JSON or zip library. Assumed: a small JSON reader and writer in the core, since stable order and unknown fields need one anyway, and zlib (already pulled in by lib3mf) for the zip.
+
+**As built** (#28). The format of this HackCAD is version 2: version 1 added the project type and told inch fractions from decimal inches; version 2 adds `naming`, the version of the rules by which parts are named, to the manifest, and a `seen` fingerprint beside each stored reference. A change of the rules for names needs a step of its own in `src/core/naming/scheme.*` and one in the format. A file of a newer HackCAD opens only after the member agrees, and keeps what it has that is new.
```
