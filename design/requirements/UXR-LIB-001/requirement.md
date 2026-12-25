---
id: UXR-LIB-001
title: Sizes always name their source
status: active
version: pending
rev: 1
area: LIB
maturity: draft
serves: [F-LIB-1]
satisfies: [F-LIB-1.AC1]
source: [SRC-15#p51]
hash: 8a2f285ed612
pins: [definition@0.11.2]
---

C1: Every library part MUST show where its dimensions come from before it is inserted.
C2: The reminder to check the maker's datasheet MUST be visible on the details of every part that is bought or cut to length.
C3: A part without a stated source MUST say "Source not stated" and MUST NOT look like a checked one.
V1: A script opens the details of every built-in part and finds a source and the reminder.
