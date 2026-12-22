---
id: R-APP-003
title: C interface, version 0
status: active
version: 0.5.0
rev: 2
page: REQ.APP
slot: reqs
order: 3
source: [F-APP-1.C2, F-APP-2.C5, SRC-15#p43, SRC-17#p7, SRC-29#p7]
constrained_by: [A-API-1, A-DOC-1, ADR-2]
requires: [R-APP-001]
hash: f382c211c409
refs: [A-API-1]
pins: [specification@0.20.18]
---

C1: A-API-1 MUST offer plain C functions, prefixed `hc_`, to create, open, save and close a document, execute a command, undo and redo, poll events, and fetch a body's mesh.
C2: A-API-1 MUST exchange commands and events as UTF-8 JSON that validates against one published schema, and report the schema version through `hc_schema_version`.
C3: A-API-1 MUST return a status code from every call that can fail and give the reason through `hc_last_error`; no C++ exception may cross the interface.
C4: A-API-1 MUST return a mesh as vertex positions, normals, triangle indices with a face ID per triangle, and edge polylines with an edge ID each.
C5: A-API-1 MUST return an error, not crash, for a null pointer, a closed document handle or text that is not JSON.
V1: A test program written in C, using only the public header, builds and extrudes a box.
