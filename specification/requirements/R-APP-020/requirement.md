---
id: R-APP-020
title: Works offline and sends nothing unasked
status: active
version: 0.2.0
rev: 0
page: REQ.APP
slot: reqs
order: 20
source: [F-APP-5.AC2, F-APP-5.C2, SRC-15#p57]
constrained_by: [A-UI-1, A-RPT-1]
design: [DLG-SHELL-03.E6]
hash: d2a3891e89c5
pins: [specification@0.10.15]
---

C1: A-UI-1 MUST make network requests only through the report sink of A-RPT-1 and the update check; no other component may open a connection.
C2: A-UI-1 MUST provide every function other than sending a problem report and checking for updates with no network, and without an account.
C3: A-UI-1 MUST keep the update check off until the member turns it on, and send nothing with it except the app version and system type.
C4: A-UI-1 MUST NOT collect usage data.
C5: A-UI-1 MUST open web addresses, such as a datasheet link, only when the member clicks them, in the system's browser.
V1: A full tutorial run with network access blocked behaves the same as with it.
