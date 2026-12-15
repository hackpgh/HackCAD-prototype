---
requirement: R-APP-013
title: Send the report to GitHub
status: implemented
version: 0.8.6
date: 2026-12-15
issue: 161
---

# R-APP-013 — Send the report to GitHub

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.8.6 | 2026-12-15 | implemented | #161 | Code unchanged. The Cancel test sends to a server that answers only after the checks and judges the best of up to 5 rounds; a sink that holds the window on purpose has to be noticed | [Tester reports](../narrative/architecture/reports.md) |
| 0.2.0 | 2026-12-14 | implemented | #151 | Unchanged sink; its tests start one fake GitHub per test class, fail instead of skipping when the server does not start where Python and openssl exist (skip only without openssl at configure time), and say why: time waited, command, process state and exit code, the server's start stages and a traceback where it is stuck, running fake servers, and a bare Python check; proven with a server that ends and one that hangs | [Tester reports](../narrative/architecture/reports.md) |
| 0.2.0 | 2026-12-14 | implemented | #11 | FeedbackSink with GitHubSink over Qt Network: label made when missing, one issue, HTTPS only with the system TLS, 15 s limit, five kinds of failure, no retry, Cancel; tested against a local fake HTTPS server (silent server with 1 s); Windows and Linux run in CI only | [Tester reports](../narrative/architecture/reports.md) |
