---
id: UXR-HELP-002
title: How messages are worded
status: active
version: 0.1.0
rev: 0
maturity: draft
area: HELP
serves: [F-APP-4]
satisfies: [F-APP-4.AC2, F-APP-4.AC3]
source: [SRC-16#p6, SRC-16#p11, SRC-15#p40]
hash: 5816bf7424e6
pins: [definition@0.11.2, design@0.16.15]
---

C1: A message MUST say what happened, then why, then what can be done, in words a newcomer knows.
C2: An error message MUST include the measured values that caused it when there are any.
C3: A failure MUST offer at least one action that moves the member on.
C4: Technical text and codes MUST be behind "Details".
C5: A message MUST NOT blame the member or use the words "invalid", "illegal" or "fatal".
V1: A review of the message catalogue finds no message without an action and none of the listed words.
