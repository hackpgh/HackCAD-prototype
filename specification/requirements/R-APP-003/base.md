---
id: R-APP-003
title: C interface, version 0
status: active
version: 0.2.0
rev: 0
page: REQ.APP
slot: reqs
order: 3
source: [F-APP-1.C2, F-APP-2.C5, SRC-15#p43, SRC-17#p7, SRC-29#p7]
constrained_by: [A-API-1, A-DOC-1, ADR-2]
requires: [R-APP-001]
hash: 076ec41a382a
---

C1: A-API-1 MUST offer plain C functions, prefixed `hc_`, to create, open, save and close a document, execute a command, poll events, and fetch a body's mesh.
C2: A-API-1 MUST exchange commands and events as UTF-8 JSON that validates against one published schema, and report the schema version through `hc_schema_version`.
C3: A-API-1 MUST return a status code from every call that can fail and give the reason through `hc_last_error`; no C++ exception may cross the interface.
C4: A-API-1 MUST return a mesh as vertex positions, normals, triangle indices with a face ID per triangle, and edge polylines with an edge ID each.
C5: A-API-1 MUST return an error, not crash, for a null pointer, a closed document handle or text that is not JSON.
V1: A test program written in C, using only the public header, builds and extrudes a box.
<!-- file: TC-1.md -->
---
id: TC-1
title: A box from plain C
verifies: [C1, C4]
---

GoogleTest, linked with a test file compiled as C11.

**Given** only the public header.
**When** the C code creates a document, executes the commands for a 40 × 20 × 10 mm extrude, polls events, fetches the body's mesh, saves, and closes.
**Then** every call returns success; the mesh has 12 triangles, 6 distinct face IDs and 12 edge polylines with distinct IDs; and every normal has length 1 within 1e-6.
<!-- file: TC-2.md -->
---
id: TC-2
title: Every message fits the schema
verifies: [C2]
---

GoogleTest, core.

**Given** the published schema, and one example of every command type and event type the core registers.
**When** each is validated, then one example with a required field removed.
**Then** all examples are valid, each reduced one is not, and no registered type lacks an example; `hc_schema_version` equals the version in the schema file.
<!-- file: TC-3.md -->
---
id: TC-3
title: Misuse gives errors, not crashes
verifies: [C3, C5]
---

GoogleTest, core, under AddressSanitizer.

**Given** one open and one closed document handle.
**When** execute is called with a null handle, the closed handle, null text, the text `{"type":`, and a command whose kernel operation throws.
**Then** each call returns an error status, `hc_last_error` gives a non-empty text, the process keeps running, and the open document still executes a valid command.
<!-- file: prose.md -->
**Requirement.** The shell reaches the core only through plain C functions whose names begin with `hc_`. They create, open, save and close a document, execute a command, poll events and fetch a body's mesh. Commands and events are UTF-8 JSON that follow one published schema, and the interface reports the schema version. Every call that can fail returns a status, with the reason available separately. C++ exceptions never cross the interface. Null pointers, closed documents and text that is not JSON give an error instead of a crash. A mesh comes with positions, normals, triangles tagged with the face they belong to, and edge lines tagged with their edge.

The function list is version 0 and grows with each stage. The exact function names other than the `hc_` prefix are for the architecture element A-API-1 to fix.

**Rationale.** The same core later serves iPad and web shells (SRC-17#p7). Face and edge IDs on the mesh are what let the shell highlight and select without touching geometry.

**Verification.** A contract test in C, and a schema check of every command and event.
