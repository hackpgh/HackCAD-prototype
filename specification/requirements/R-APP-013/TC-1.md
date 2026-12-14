---
id: TC-1
title: One issue, with its label
verifies: [C1, C2, C3]
---

Against a fake server; and once with a recording sink in place of the GitHub one.

**Given** a server that answers 404 for the label, 201 for creating the label and 201 with number 57 for the issue.
**When** the report from R-APP-012.TC-1 is sent; then again with the label request answering 403.
**Then** each send makes exactly one issue request, to `/repos/hackpgh/HackCAD-prototype/issues`, with the previewed title and text and the label `tester-report`; the result is number 57 with its address; and the recording sink receives the same report through the same call.
