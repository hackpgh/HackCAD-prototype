---
id: R-APP-006.CR-1
target: R-APP-006
kind: revision
version: 0.4.2
date: 2026-12-14
issue: 5
summary: "as built (#5): a second original gets a number; the app version stays with a newer format version"
from: 3957e263e414
to: fb929f5f36de
---

## Clauses

@ C3 edit
~ A-FILE-1 MUST keep a copy of the original as `‹name›.v<N>.hackcad` beside the project before the first save in a newer format, and not overwrite an existing [-copy.-]{+copy; when that is of another file, the new copy is called `‹name›.v<N>-2.hackcad`, and so on.+}
@ C5 edit
~ A-FILE-1 MUST keep the higher format version [-number-]{+number, and the app version with it,+} when it saves a file written by a newer version.

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -11 +11,3 @@
 **Then** one copy exists, named with its old version number and byte-identical to the original, and the second save does not change it.
+
+The formats are made up, because version 0 is the only one: the file is of version 0 and the current version is 2. Another old file of the same name is then saved over as well, and its original is kept as `bracket.v0-2.hackcad`.
--- a/prose.md
+++ b/prose.md
@@ -4,2 +4,6 @@
 
+The app version stays with the format version, so that the message at the next opening still names the HackCAD that the file needs.
+
+Version 0 is the first and the current one, so there are no migration functions yet; the order is tested with made-up later formats. The question to the member belongs to the start screen (SCR-SHELL-01.S6), which is not built. The C interface already answers `HC_NEWER_FILE`, and `hc_open_newer` opens the file.
+
 **Rationale.** Members' files outlive app versions, and lab computers are not all updated on the same day.
```
