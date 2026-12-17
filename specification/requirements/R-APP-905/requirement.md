---
id: R-APP-905
title: Memory checks, coverage and comment reports
status: active
version: 0.2.0
rev: 0
page: REQ.APP
slot: reqs
order: 905
source: [ADR-2.C1, SRC-17#p4, SRC-17#p10, SRC-29#p1, SRC-15#p59]
constrained_by: [A-BLD-1]
requires: [R-APP-904]
hash: d089a789bc24
pins: [specification@0.10.28]
---

C1: A-BLD-1 MUST run all tests labelled `core` with AddressSanitizer and UndefinedBehaviorSanitizer on Linux on every push, in a job that fails on any finding
C2: A-BLD-1 MUST publish a line-coverage report of `hackcad_core` on every push that states the percentage and the 85% target
C3: A-BLD-1 MUST publish a report of files, classes and functions in `include/` and `src/` without a Doxygen comment
C4: A-BLD-1 MUST NOT fail the workflow because coverage is below 85% or comments are missing
V1: An out-of-bounds read turns the sanitizer job red; a coverage of 50% leaves the workflow green with the number in the report
