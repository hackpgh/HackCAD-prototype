---
requirement: R-TYPE-002
title: Space profiles override built-in ones
status: implemented
version: 0.8.6
date: 2026-12-15
issue: 161
---

# R-TYPE-002 — Space profiles override built-in ones

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.8.6 | 2026-12-15 | implemented | #161 | Time of the folder that does not answer is not judged in the simulator | [Units and project types](../narrative/architecture/units-and-types.md) |
| 0.4.5 | 2026-12-14 | implemented | #8 | The window says when a project opens as another type, because its own is not known here | [Units and project types](../narrative/architecture/units-and-types.md) |
| 0.4.4 | 2026-12-14 | partial | #7 | Files in profiles/ of the space folder change built-in types and add new ones; faulty files are ignored and named in the settings; 2 s limit; the project keeps its type and the built-in one it is based on (file format 1). Passed on macOS, Windows and Linux. Not met in the app: the notice when a project opens as another type (TC-3), since nothing opens a project yet; the core reports it | [Units and project types](../narrative/architecture/units-and-types.md) |
| 0.4.4 | 2026-12-14 | partial | #7 | Files in profiles/ of the space folder change built-in types and add new ones; faulty files are ignored and named in the settings; 2 s limit; the project keeps its type and the built-in one it is based on (file format 1). Passed on macOS; Linux and Windows not run yet. Not met in the app: the notice when a project opens as another type (TC-3), since nothing opens a project yet; the core reports it | [Units and project types](../narrative/architecture/units-and-types.md) |
