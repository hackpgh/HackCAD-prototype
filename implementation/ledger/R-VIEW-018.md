---
requirement: R-VIEW-018
title: Bring into view on demand, and turn the automatic move off
status: implemented
version: 0.19.0
date: 2026-12-19
issue: 272
---

# R-VIEW-018 — Bring into view on demand, and turn the automatic move off

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.19.0 | 2026-12-19 | implemented | #272 | View ▸ Bring into view (Shift+F), right after Zoom to fit, brings the chosen steps' area to the middle even when it is near the middle already, else the selection, else the whole model; Zoom to fit frames the chosen steps' area, also of a step joined into an earlier body, which now stays selected across a rebuild; the Navigation page of Settings has the checkbox Bring a chosen step into view, checked at first, stored for the member, which stops the automatic move. Tested with made events; the setting is read back by a new Settings, not across a real restart | [3D view](../narrative/architecture/viewport.md) |
