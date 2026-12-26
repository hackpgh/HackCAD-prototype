---
requirement: R-APP-027
title: All wording can be translated
status: partial
version: 0.21.0
date: 2026-12-25
issue: 142
---

# R-APP-027 — All wording can be translated

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.21.0 | 2026-12-25 | partial | #142 | Audit #354: no clause changed; as built. Built: Qt Linguist .ts files from the app's or the profile's translations folder, read at start without a build; English for missing entries; plural rules and numbered placeholders; English source by the hackcad_translations target; the core's register of messages with bodies exported; data never translated; screen_words_test with a marking translator on every registered screen. Left: the core's other sentences are English passed through CoreWords and are not in the English source; open windows change language only at the next start | [Languages, names and keys](../narrative/architecture/languages-and-keys.md) |
| 0.2.0 | 2026-12-22 | partial | #142 | Qt Linguist .ts files from the app's or the profile's translations folder, read at start without a build; English for missing entries; plural rules and numbered placeholders; English source by the hackcad_translations target; the core's register of messages with bodies exported; data never translated; screen_words_test with a marking translator on every registered screen. Left: the core's other sentences are English passed through CoreWords and are not in the English source; open windows change language only at the next start | [Languages, names and keys](../narrative/architecture/languages-and-keys.md) |
