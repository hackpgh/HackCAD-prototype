---
id: ADR-7
title: App-to-app screenshot baselines
status: active
version: 0.2.0
rev: 0
page: ARCH.3
slot: decisions
order: 7
hash: 668a3a1955b9
---

D1: Acceptance pictures are compared with the app's own earlier accepted capture of the same step on the same operating system
O1: rejected: comparing with tutorial images — they are drawings of an intended design and would always differ
O2: rejected: no picture comparison — layout and drawing faults would pass unnoticed
O3: rejected: accepting new pictures automatically — regressions would become the baseline
C1: Whether a step is right is decided on model state; a picture that differs from its baseline fails the step as a regression
C2: Baselines change only through the accept command
