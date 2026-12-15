---
requirement: R-APP-014
title: Tester token and the report form
status: implemented
version: 0.2.0
date: 2026-12-14
issue: 151
---

# R-APP-014 — Tester token and the report form

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2026-12-14 | implemented | #151 | Unchanged token and form; its tests share one fake GitHub per test class, fail rather than skip when it does not start, and show an unreachable GitHub with a route that drops the connection instead of stopping the server | [Tester reports](../narrative/architecture/reports.md) |
| 0.2.0 | 2026-12-14 | implemented | #11 | Token only in Keychain, Credential Manager or the Secret Service (libsecret by dlopen), checked before storing, never shown again; menu item follows the token; draft kept until sent; repository owner/name; TC-M1 is manual and not run | [Tester reports](../narrative/architecture/reports.md) |
