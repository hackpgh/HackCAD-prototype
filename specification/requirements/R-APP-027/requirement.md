---
id: R-APP-027
title: All wording can be translated
status: active
version: pending
rev: 1
page: REQ.APP
slot: reqs
order: 27
source: [F-APP-5.C6, SRC-15#p58]
constrained_by: [A-UI-1, A-API-1]
design: [DLG-SHELL-03.E1, DLG-SHELL-03.S2]
requires: [R-TYPE-004]
hash: dc540c050849
pins: [specification@0.20.18]
refs: [A-API-1, A-UI-1]
---

C1: A-UI-1 MUST take every text a member sees from a translation catalogue, with English as the source.
C2: A-API-1 MUST send messages from the core as a message ID with named values, never as a finished sentence.
C3: A-UI-1 MUST show the English text for an entry that is not translated.
C4: A-UI-1 MUST load community translations from files, without a new build of the app.
C5: A-UI-1 MUST support plural forms and placeholders that change their order.
C6: A-UI-1 MUST leave project data unchanged by the language: parameter names, features' stored names and numbers in files.
V1: With a test language that marks every text, no unmarked text is visible.
