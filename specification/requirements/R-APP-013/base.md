---
id: R-APP-013
title: Send the report to GitHub
status: active
version: 0.2.0
rev: 0
page: REQ.APP
slot: reqs
order: 13
source: [F-APP-3.C4, F-APP-3.AC1, F-APP-3.AC3, SRC-29#p8, SRC-29#p9, SRC-17#p8]
constrained_by: [A-RPT-1]
design: [DLG-HELP-01.S1, DLG-HELP-01.S2, DLG-HELP-01.S3, DLG-HELP-01.S4, DLG-HELP-01.S5, DLG-HELP-01.S6, FL-HELP-04]
requires: [R-APP-012]
hash: a170c71abd5e
---

C1: A-RPT-1 MUST send reports through one feedback-sink interface, so that another sink can replace the GitHub one without a change to the form.
C2: A-RPT-1 MUST create one issue with the label `tester-report` in the configured repository, which is `hackpgh/HackCAD-prototype` by default, and return the issue's number and address.
C3: A-RPT-1 MUST create the label when the repository lacks it, and still create the issue when the label cannot be created.
C4: A-RPT-1 MUST send only over HTTPS with certificate checks, and give up after 15 s.
C5: A-RPT-1 MUST report failures as one of: no connection, token refused (401 or 403), repository not found (404), wait until a given time (403 or 429 with a rate limit), or server error (5xx), and MUST NOT repeat a send by itself.
C6: A-RPT-1 MUST send without blocking the interface and stop when the tester cancels.
V1: Against a fake server, one send makes one issue request with the previewed title and text.
<!-- file: TC-1.md -->
---
id: TC-1
title: One issue, with its label
verifies: [C1, C2, C3]
---

Against a fake server; and once with a recording sink in place of the GitHub one.

**Given** a server that answers 404 for the label, 201 for creating the label and 201 with number 57 for the issue.
**When** the report from R-APP-012.TC-1 is sent; then again with the label request answering 403.
**Then** each send makes exactly one issue request, to `/repos/hackpgh/HackCAD-prototype/issues`, with the previewed title and text and the label `tester-report`; the result is number 57 with its address; and the recording sink receives the same report through the same call.
<!-- file: TC-2.md -->
---
id: TC-2
title: Repository from configuration
verifies: [C2]
---

Against a fake server.

**Given** the configured repository `example/tools`.
**When** a report is sent.
**Then** the request goes to `/repos/example/tools/issues`.
<!-- file: TC-3.md -->
---
id: TC-3
title: Each failure is told apart
verifies: [C4, C5]
---

Against a fake server, simulated clock.

**Given** servers that answer 401, 404, 429 with a reset time of 15:10, and 503; one that never answers; a closed port; one with an untrusted certificate; and an `http://` address.
**When** a report is sent to each.
**Then** the results are: token refused; repository not found; wait until 15:10; server error; no connection, after 15 s; no connection; no connection; and refused before any request. Each server saw at most one issue request.
<!-- file: TC-4.md -->
---
id: TC-4
title: Cancel while sending
verifies: [C6]
---

Qt Test, shell.

**Given** a server that answers after 5 s.
**When** "Send report" is clicked, the viewport is orbited, and "Cancel" is clicked after 1 s.
**Then** the viewport turned during the wait, the form returns within 0.5 s with its text, and no success message follows.
<!-- file: prose.md -->
**Requirement.** Reports go through one interface, so that a relay server can later replace GitHub without changing the form. The GitHub sink creates one issue labelled `tester-report` in the configured repository, `hackpgh/HackCAD-prototype` by default, and returns its number and address. If the label does not exist it is created; if that fails, the issue is still created. Only HTTPS with certificate checks is used, and a send is given up after 15 seconds (assumed). Failures are told apart: no connection, token refused, repository not found, wait until a given time, or server error. A failed send is never repeated automatically, because that could create two issues. Sending does not block the app and can be cancelled.

**Rationale.** Per-tester tokens are a temporary solution (SRC-17#p8); the interface keeps the change small.

**Verification.** GoogleTest or Qt Test against a fake HTTP server on the local machine. The test build accepts its certificate; nothing is ever sent to GitHub from a test.
