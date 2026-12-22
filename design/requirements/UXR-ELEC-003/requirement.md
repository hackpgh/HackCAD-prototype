---
id: UXR-ELEC-003
title: Say what is wrong and what to do
status: active
version: 0.1.0
rev: 0
area: ELEC
source: [SRC-21#p5, SRC-21#p10, SRC-21#p16, SRC-16#p32]
serves: [F-ELEC-2, F-ELEC-3, F-ELEC-4, F-ELEC-7]
applies_to: [SCR-ELEC-01, SCR-ELEC-02, SCR-ELEC-05, SCR-ELEC-06, SCR-ELEC-07, SCR-ELEC-09]
maturity: draft
hash: c3b50bcbc841
pins: [definition@0.11.2, design@0.16.15]
---

C1: A refusal or warning MUST name the part or net and give the reason in one sentence, without error codes.
C2: Where a fix exists, at least one MUST be offered next to the message or next to the problem itself.
C3: A problem that can be known before a part is dropped or a file is written MUST be shown before that moment.
V1: Every message in the design of this area names a part, net, size or file, and those with a fix have a button for it.
