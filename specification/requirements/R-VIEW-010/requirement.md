---
id: R-VIEW-010
title: Show print colours or materials
status: active
version: 0.2.0
rev: 0
page: REQ.VIEW
slot: reqs
order: 10
source: [F-VIEW-6.AC3, F-VIEW-6.C3, SRC-15#p30, SRC-24#p19]
constrained_by: [A-UI-1, A-REND-1]
design: [SCR-SHELL-06.E6, SCR-SHELL-09.S3]
requires: [R-VIEW-009]
hash: 17a3ed2e154f
pins: [specification@0.10.28]
---

C1: A-UI-1 MAY offer in the View menu "Show print colours" and "Show materials", one of which is always on.
C2: A-REND-1 MUST draw each body and face, while print colours are shown, opaque in the colour of its filament slot, and bodies that are not printed in neutral grey.
C3: A-UI-1 MUST show print colours at first in the Print workspace and materials in the others, and remember the member's choice per workspace while the project is open.
C4: A-UI-1 MUST NOT change any stored appearance or slot when the view is switched.
V1: A translucent window shows its filament's colour, then is translucent again.
