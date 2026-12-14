---
id: R-APP-916
title: Test programs read the model with one read-only query
status: active
version: 0.5.0
rev: 0
page: REQ.APP
slot: reqs
order: 916
source: [A-API-1.P5, R-APP-906.C7, R-VIEW-011.C8]
constrained_by: [A-API-1, A-DOC-1]
requires: [R-APP-003]
hash: 22f162a83818
---

C1: A-API-1 MUST offer `hc_query`, which takes a context, the name of a view and its arguments as JSON, and returns the view as UTF-8 JSON that validates against the published schema, owned by the context until the next call of this function
C2: A-API-1 MUST offer the views `project` (name, type, units and tool sets) and `outline` (the parts and the features of each), each with the content that `hc_get_project` and `hc_get_outline` give
C3: A-API-1 MUST NOT add a command to the log, queue an event or change the document revision when a view is read
C4: A-API-1 MUST return the not-found status for a view it does not know, and the bad-argument status for arguments that are not JSON or that the view does not accept, each with the reason through `hc_last_error`
C5: A-API-1 MUST return an error, not crash, for a null pointer, and the no-document status for a closed document handle
C6: A-API-1 MUST add the views for history, parameters, constraints, warnings, tables, toolpaths and measurements one by one with the feature that owns them, and MUST NOT change an earlier view's shape without changing the schema version
V1: A test program reads `project` and `outline` of a new document and of one with an extrude; a fixed document revision before and after is the same, and the command log has the same length
<!-- file: TC-1.md -->
---
id: TC-1
title: Project and outline of a new document
verifies: [C1, C2]
---

GoogleTest on the public header.

**Given** a new 3D print project named `bit-bins` with the tool sets Motion and Electronics, and one with an extrude.
**When** `hc_query` is called with `project` and with `outline`.
**Then** `project` names type `print3d`, the name, units `mm` and the tool sets; `outline` lists no parts for the first and the extruded part with its feature for the second; both texts validate against the schema.
<!-- file: TC-2.md -->
---
id: TC-2
title: A read changes nothing
verifies: [C3]
---

**Given** a document with two commands in its log, and a note of its revision and of its queued events.
**When** `hc_query` reads each view three times.
**Then** the revision, the length of the log and the events polled are the same as before.
<!-- file: TC-3.md -->
---
id: TC-3
title: Bad queries are refused
verifies: [C4, C5, C6]
---

**Given** a context with a document, and one that was closed.
**When** `hc_query` is called with an unknown view, with arguments that are not JSON, with null pointers, and on the closed context.
**Then** each call returns an error status and not a crash, and `hc_last_error` names the reason; the unknown view is the not-found status; and the schema version is the same before and after the added views.
<!-- file: prose.md -->
**Requirement.** Anything that has to look at the model without changing it asks the core with one function, `hc_query`, and gets JSON back. The first two views are `project` (name, type, units, tool sets) and `outline` (parts and their features), which carry what the shell already reads with `hc_get_project` and `hc_get_outline`. A read never makes a log entry, an event or a new revision. An unknown view or bad arguments give an error with a reason. The other views that A-API-1 lists (history, parameters, constraints, warnings, tables, toolpaths, measurements) arrive with the features that need them, and each takes its place beside the first two.

**Rationale.** The acceptance scripts of R-APP-906 check results through the core, as the interface of a future iPad or web shell would, and not by reading the shell's own objects. The query is one function for every read so that the schema, the checks and the error handling are written once. The view names and the status values are assumed; the existing read functions stay.

**Verification.** A test reads both views before and after reading them again, and the revision and the log do not move.
