---
requirement: R-APP-004
title: The .hackcad file
status: implemented
version: 0.20.11
date: 2026-12-21
issue: 55
---

# R-APP-004 — The .hackcad file

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.20.11 | 2026-12-21 | implemented | #55 | C3: the copy of a library part is kept in library/<ID>.json and the project opens from it with its library folder gone (library_kept tests, through library::keep(), as no command inserts a part yet) | [Project files and recovery](../narrative/architecture/files.md), [Library parts and the Library rail](../narrative/architecture/library.md) |
| 0.4.2 | 2026-12-15 | implemented | #168 | Audit (#168): C7 and C8 hold: the reader refuses a name that is there twice, a split archive and one over 4 GB, entries are written stored and deflate is read (tests/core/zip_test.cpp, files_test.cpp) | [Project files and recovery](../narrative/architecture/files.md) |
| 0.2.0 | 2026-12-14 | partial | #5 | Project files as zip archives with manifest and document, unknown content kept, damaged files refused. Not yet: library parts, parameters, shape cache and thumbnail | [Project files and recovery](../narrative/architecture/files.md) |
