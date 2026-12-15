---
id: R-APP-013
title: Send the report to GitHub
status: active
version: 0.8.6
rev: 1
page: REQ.APP
slot: reqs
order: 13
source: [F-APP-3.C4, F-APP-3.AC1, F-APP-3.AC3, SRC-29#p8, SRC-29#p9, SRC-17#p8]
constrained_by: [A-RPT-1]
design: [DLG-HELP-01.S1, DLG-HELP-01.S2, DLG-HELP-01.S3, DLG-HELP-01.S4, DLG-HELP-01.S5, DLG-HELP-01.S6, FL-HELP-04]
requires: [R-APP-012]
hash: 6a61e601b269
refs: [A-RPT-1]
---

C1: A-RPT-1 MUST send reports through one feedback-sink interface, so that another sink can replace the GitHub one without a change to the form.
C2: A-RPT-1 MUST create one issue with the label `tester-report` in the configured repository, which is `hackpgh/HackCAD-prototype` by default, and return the issue's number and address.
C3: A-RPT-1 MUST create the label when the repository lacks it, and still create the issue when the label cannot be created.
C4: A-RPT-1 MUST send only over HTTPS with certificate checks, and give up after 15 s.
C5: A-RPT-1 MUST report failures as one of: no connection, token refused (401 or 403), repository not found (404), wait until a given time (403 or 429 with a rate limit), or server error (5xx), and MUST NOT repeat a send by itself.
C6: A-RPT-1 MUST send without blocking the interface and stop when the tester cancels.
V1: Against a fake server, one send makes one issue request with the previewed title and text.
