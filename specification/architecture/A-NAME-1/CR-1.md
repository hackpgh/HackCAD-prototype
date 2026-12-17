---
id: A-NAME-1.CR-1
target: A-NAME-1
kind: correction
version: 0.10.15
date: 2026-12-16
issue: "#178"
summary: "as built (#178): audit of the specification against the code at cdc21fa8; clauses, tests and prose of the card, naming, rebuild, dimension, files and shell as built"
from: da6e64cc1fd7
to: 1375e86d53ba
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 Names are built from the operation history the kernel adapter returns. OCCT's own naming framework is not used, because HackCAD's names must also work without a kernel-specific document.
+
+**As built** (#28). `src/core/naming` has the scheme of names and its versions (`scheme.*`), the names of faces, edges and corners (`names.*`), the reference with its fingerprint and the three answers found, likely and lost (`reference.*`), what a file stores (`stored.*`) and the words of the cards (`words.*`). A likely match is flagged and changes nothing until a member accepts it; two parts about equally alike are lost. The score is 0.40 neighbours, 0.25 direction, 0.25 position and 0.10 size; likely needs at least 0.80 and 0.10 above the second. On the corpus of 51 models and 249 edits 1,051 references were right, 1 marked and 2 lost, and none was wrong; the corpus has to grow to 200 models and the tutorials for 1.0.
```
