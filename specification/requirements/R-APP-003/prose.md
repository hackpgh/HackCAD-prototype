**Requirement.** The shell reaches the core only through plain C functions whose names begin with `hc_`. They create, open, save and close a document, execute a command, undo and redo, poll events and fetch a body's mesh. Commands and events are UTF-8 JSON that follow one published schema, and the interface reports the schema version. Every call that can fail returns a status, with the reason available separately. C++ exceptions never cross the interface. Null pointers, closed documents and text that is not JSON give an error instead of a crash. A mesh comes with positions, normals, triangles tagged with the face they belong to, and edge lines tagged with their edge.

Until the `.hackcad` file exists (R-APP-004), `hc_save` writes the document's JSON text to the path it is given and `hc_open` reads it back; such files are not promised to open later. A message with a field the schema does not name is refused. A context stays after `hc_close`, and `hc_new` or `hc_open` gives it a document again; using it after `hc_destroy` is not detected.

The function list is version 0 and grows with each stage. The exact function names other than the `hc_` prefix are for the architecture element A-API-1 to fix.

**Rationale.** The same core later serves iPad and web shells (SRC-17#p7). Face and edge IDs on the mesh are what let the shell highlight and select without touching geometry.

**Verification.** A contract test in C, and a schema check of every command and event.
