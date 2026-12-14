---
id: R-APP-001.CR-1
target: R-APP-001
kind: revision
version: 0.3.4
date: 2026-12-14
issue: 3
summary: "as built (#3): optional group, unknown fields and repeated ids refused, events for undo and redo"
from: 7ab70a7033e7
to: 6b65455ecde4
---

## Clauses

@ C2 edit
~ A-DOC-1 MUST serialise each command as JSON with the fields `schema` (integer, starting at 1), `type`, `args` and `id`, and {+`group` when it belongs to a group, and +}executing the serialised form MUST give the same document as executing the original.
@ C3 edit
~ A-DOC-1 MUST reject a command with an unknown `type`, a newer [-`schema` or-]{+`schema`,+} arguments that do not fit the type,{+ a field it does not know or an `id` that is already in the log,+} return an error naming the field, and leave the document and the log unchanged.
@ C4 edit
~ A-DOC-1 MUST emit, after each successful command, [-events-]{+undo and redo, an event+} that [-name-]{+names+} every entity added, changed and removed.

## Files

```diff
--- a/TC-3.md
+++ b/TC-3.md
@@ -9,3 +9,3 @@
 **Given** a document with part "Box" and no pending events.
-**When** the extrude distance is previewed at 15, 16 and 17 mm, the part is selected, and then a command sets the distance to 17 mm.
+**When** the extrude distance is previewed at 15, 16 and 17 mm, a command that would select the part is sent and refused, because the core knows no selection, and then a command sets the distance to 17 mm.
 **Then** the log grows by exactly 1, and the events after the command list the extrude feature as changed and nothing as added or removed.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** A document changes only through commands. Each committed command is written as JSON with a schema number (starting at 1), a type, its arguments and an ID, and is added to the document's command log. Running the written form again gives the same document. A command with an unknown type, a newer schema number or unsuitable arguments is refused with an error that names the field, and nothing changes. After each command the document announces which entities were added, changed or removed. Previews, selections and camera moves are not commands and leave no log entry.
+**Requirement.** A document changes only through commands. Each committed command is written as JSON with a schema number (starting at 1), a type, its arguments and an ID, and is added to the document's command log. Running the written form again gives the same document. A command with an unknown type, a newer schema number, unsuitable arguments, an unknown field or an ID that was used before is refused with an error that names the field, and nothing changes. After each command, undo and redo the document announces which entities were added, changed or removed. Previews, selections and camera moves are not commands and leave no log entry; the core knows neither selection nor camera. A part counts as changed when its own name changes, not when one of its features does.
 
```
