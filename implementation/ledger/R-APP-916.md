---
requirement: R-APP-916
title: Test programs read the model with one read-only query
status: implemented
version: 0.6.0
date: 2026-12-15
issue: 168
---

# R-APP-916 — Test programs read the model with one read-only query

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.6.0 | 2026-12-15 | implemented | #168 | Audit (#168): C2 holds: the view project gives the type in use, units and precision (tests/core/query_test.cpp); hc_query has eleven views | [Document store and C interface](../narrative/architecture/document.md) |
| 0.5.0 | 2026-12-14 | implemented | #149 | hc_query with the views project and outline, built from the same functions as hc_get_project and hc_get_outline; reads change nothing; unknown views and bad arguments refused with a reason; each view has query:/view: schema entries. The other views (C6) come with their features. | [Document store and C interface](../narrative/architecture/document.md) |
