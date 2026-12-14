---
id: A-API-1.CR-3
target: A-API-1
kind: revision
version: 0.3.4
date: 2026-12-14
issue: 3
summary: "as built (#3): undo, redo, the schema version, and one schema file built into the core"
from: 11e4968db984
to: d84b919c3a0c
---

## Clauses

@ P7 edit
~ provides: the [-command,-]{+schema+} [-event-]{+of all commands+} and [-query schema,-]{+events,+} with its version number, as {+one +}JSON Schema [-files-]{+file+} [-in-]{+beside+} the [-code-]{+header,+} [-repository-]{+`hc_schema.json`; queries join it with `hc_query`+}
@ P10 insert after P9
+ provides: `hc_undo` and `hc_redo` — take back and bring back one step, or report that there is none
@ P11 insert after P10
+ provides: `hc_schema_version` — the version of the schema, which is also the `schema` field of every command and event

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-The functions are declared in one header, `hackcad/hc_api.h`, and start with `hc_`. Commands, events and queries are UTF-8 JSON validated against the schema files that live beside the header in the code repository; meshes are plain binary arrays, because they are large. Lengths cross the interface in millimetres and angles in degrees (assumed: the sources do not fix the interface units); a value the user typed also travels as its original expression, such as `3 in + 5 mm`.
+The functions are declared in one header, `hackcad/hc_api.h`, and start with `hc_`. Commands, events and queries are UTF-8 JSON described by `hc_schema.json` beside the header in the code repository. That file is built into the core, which checks every command against it; meshes are plain binary arrays, because they are large. Lengths cross the interface in millimetres and angles in degrees (assumed: the sources do not fix the interface units); a value the user typed also travels as its original expression, such as `3 in + 5 mm`.
 
```
