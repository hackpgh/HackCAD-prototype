---
id: A-RPT-1
title: Problem report sink
status: active
version: 0.2.0
rev: 0
page: ARCH.1
slot: elements
order: 25
level: component
realizes: [F-APP-3]
hash: 4665bd077fc8
---

P1: provides: `build_report(title, notes, system)` — the exact text that will be posted
P2: provides: feedback sink interface — `send(report)` with success, the issue link, or the reason it failed
P3: provides: GitHub sink — request and reply handling for creating an issue and its label
K1: The sink MUST NOT send anything that was not shown in the preview
K2: The token MUST NOT be written to a file, a log, a report or the document
K3: A failed send MUST keep the tester's text and give the reason
K4: Reports MUST be text only, with no attachments
