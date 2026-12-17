---
id: R-APP-014
title: Tester token and the report form
status: active
version: 0.2.0
rev: 0
page: REQ.APP
slot: reqs
order: 14
source: [F-APP-3.AC2, F-APP-3.AC3, F-APP-3.AC4, F-APP-3.C5, F-APP-3.C6, SRC-17#p8]
constrained_by: [A-RPT-1, A-UI-1]
design: [DLG-HELP-01, DLG-HELP-02, UC-HELP-04]
requires: [R-APP-013]
hash: f6e3e7001ce2
pins: [specification@0.10.28]
---

C1: A-RPT-1 MUST keep the token only in the system credential store: Keychain on macOS, Credential Manager on Windows, the Secret Service on Linux.
C2: A-RPT-1 MUST NOT write the token to a settings file, log, journal, report or error message, and MUST refuse to store it when no credential store is available.
C3: A-UI-1 MUST show Help ▸ "Report a problem" only while a token is stored, and update the menu without a restart.
C4: A-RPT-1 MUST check a new token against the configured repository before storing it, store nothing when it is refused, and store it unchecked only when GitHub cannot be reached and the tester confirms.
C5: A-UI-1 MUST show in the form the complete report as it will be posted, updated as the tester types, with the repository and label.
C6: A-UI-1 MUST keep the title and notes after a failed send, a cancel or closing the form, until the report is sent or the app closes.
C7: A-UI-1 MUST let the tester set the repository as `owner/name`, and refuse any other form.
V1: A search of everything the app writes finds no token.
