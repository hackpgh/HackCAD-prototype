---
requirement: R-APP-013
title: Send the report to GitHub
status: implemented
version: 0.2.0
date: 2026-12-14
issue: 11
---

# R-APP-013 — Send the report to GitHub

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2026-12-14 | implemented | #11 | FeedbackSink with GitHubSink over Qt Network: label made when missing, one issue, HTTPS only with the system TLS, 15 s limit, five kinds of failure, no retry, Cancel; tested against a local fake HTTPS server (silent server with 1 s); Windows and Linux run in CI only | [Tester reports](../narrative/architecture/reports.md) |
