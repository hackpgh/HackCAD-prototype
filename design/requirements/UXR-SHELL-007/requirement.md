---
id: UXR-SHELL-007
title: The lower-right corner holds overlays
status: active
version: 0.1.0
rev: 0
maturity: draft
area: SHELL
serves: [F-VIEW-5]
satisfies: [F-VIEW-5.AC3]
source: [SRC-16#p7, SRC-28#p6]
applies_to: [SCR-SHELL-08, SCR-SHELL-05]
hash: f3858a35a286
pins: [definition@0.12.1, design@0.17.1]
---

C1: Interactive overlays MUST sit in the viewport's lower-right corner and stack upwards: the status block at the bottom, then any preview.
C2: Overlays MUST NOT cover the centre of the viewport, and the toolbar and sketch header MUST stay free of them.
V1: With the status block open and a history preview showing at 1280 × 800, neither covers the viewport's centre or the other.
