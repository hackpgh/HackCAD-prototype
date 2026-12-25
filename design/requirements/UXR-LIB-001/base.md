---
id: UXR-LIB-001
title: Sizes always name their source
status: active
version: 0.1.0
rev: 0
area: LIB
maturity: draft
serves: [F-LIB-1]
satisfies: [F-LIB-1.AC1]
source: [SRC-15#p51]
hash: 41d8f7c76eda
pins: [definition@0.11.2, design@0.16.15]
---

C1: Every library part MUST show where its dimensions come from before it is inserted.
C2: The reminder to check the maker's datasheet MUST be visible on the details of every bought part.
C3: A part without a stated source MUST say "Source not stated" and MUST NOT look like a checked one.
V1: A script opens the details of every built-in part and finds a source and the reminder.
<!-- file: prose.md -->
A wrong hole pattern is noticed only after cutting. Naming the source is cheaper than a ruined panel.
