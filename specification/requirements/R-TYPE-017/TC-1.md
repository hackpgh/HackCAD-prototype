---
id: TC-1
title: The common list and the profiles
verifies: [C1, C2, C6]
---

Framework: GoogleTest.

**Given** the shipped data files, and a space profile for woodworking that lists `sketch` and `joinery`.

**When** the profiles are read.

**Then** the common list is exactly `sketch`, `extrude`, `revolve`, `sweep`, `loft`, `edges`, `hole`, `pattern`, `mirror`, `combine`, `measure`; no built-in profile lists any of them, and each lists exactly the tools of C2; the space profile's tools are `sketch` once, among the common tools, and then `joinery`.
