---
id: R-APP-916
title: Test programs read the model with one read-only query
status: active
version: 0.6.0
rev: 1
page: REQ.APP
slot: reqs
order: 916
source: [A-API-1.P5, R-APP-906.C7, R-VIEW-011.C8]
constrained_by: [A-API-1, A-DOC-1]
requires: [R-APP-003]
hash: d44a1a7e3f8c
refs: [A-API-1]
pins: [specification@0.10.15]
---

C1: A-API-1 MUST offer `hc_query`, which takes a context, the name of a view and its arguments as JSON, and returns the view as UTF-8 JSON that validates against the published schema, owned by the context until the next call of this function
C2: A-API-1 MUST offer the views `project` (name, type, the type in use, units, precision and tool sets) and `outline` (the parts and the features of each), each with the content that `hc_get_project` and `hc_get_outline` give
C3: A-API-1 MUST NOT add a command to the log, queue an event or change the document revision when a view is read
C4: A-API-1 MUST return the not-found status for a view it does not know, and the bad-argument status for arguments that are not JSON or that the view does not accept, each with the reason through `hc_last_error`
C5: A-API-1 MUST return an error, not crash, for a null pointer, and the no-document status for a closed document handle
C6: A-API-1 MUST add the views for history, parameters, constraints, warnings, tables, toolpaths and measurements one by one with the feature that owns them, and MUST NOT change an earlier view's shape without changing the schema version
V1: A test program reads `project` and `outline` of a new document and of one with an extrude; a fixed document revision before and after is the same, and the command log has the same length
