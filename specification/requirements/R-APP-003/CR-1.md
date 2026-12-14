---
id: R-APP-003.CR-1
target: R-APP-003
kind: revision
version: 0.3.4
date: 2026-12-14
issue: 3
summary: "as built (#3): undo and redo, and an interim file until the .hackcad file"
from: 076ec41a382a
to: eced69e5ed3e
---

## Clauses

@ C1 edit
~ A-API-1 MUST offer plain C functions, prefixed `hc_`, to create, open, save and close a document, execute a command, {+undo and redo, +}poll events, and fetch a body's mesh.

## Files

```diff
--- a/TC-3.md
+++ b/TC-3.md
@@ -9,3 +9,3 @@
 **Given** one open and one closed document handle.
-**When** execute is called with a null handle, the closed handle, null text, the text `{"type":`, and a command whose kernel operation throws.
+**When** execute is called with a null handle, the closed handle, null text, the text `{"type":`, and a command type added by the test whose work throws, because no built-in command calls the kernel.
 **Then** each call returns an error status, `hc_last_error` gives a non-empty text, the process keeps running, and the open document still executes a valid command.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,4 @@
-**Requirement.** The shell reaches the core only through plain C functions whose names begin with `hc_`. They create, open, save and close a document, execute a command, poll events and fetch a body's mesh. Commands and events are UTF-8 JSON that follow one published schema, and the interface reports the schema version. Every call that can fail returns a status, with the reason available separately. C++ exceptions never cross the interface. Null pointers, closed documents and text that is not JSON give an error instead of a crash. A mesh comes with positions, normals, triangles tagged with the face they belong to, and edge lines tagged with their edge.
+**Requirement.** The shell reaches the core only through plain C functions whose names begin with `hc_`. They create, open, save and close a document, execute a command, undo and redo, poll events and fetch a body's mesh. Commands and events are UTF-8 JSON that follow one published schema, and the interface reports the schema version. Every call that can fail returns a status, with the reason available separately. C++ exceptions never cross the interface. Null pointers, closed documents and text that is not JSON give an error instead of a crash. A mesh comes with positions, normals, triangles tagged with the face they belong to, and edge lines tagged with their edge.
+
+Until the `.hackcad` file exists (R-APP-004), `hc_save` writes the document's JSON text to the path it is given and `hc_open` reads it back; such files are not promised to open later. A message with a field the schema does not name is refused. A context stays after `hc_close`, and `hc_new` or `hc_open` gives it a document again; using it after `hc_destroy` is not detected.
 
```
