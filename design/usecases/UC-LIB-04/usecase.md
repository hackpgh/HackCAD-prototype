---
id: UC-LIB-04
title: Suggest a change to a shared part
status: active
version: 0.16.7
rev: 1
area: LIB
maturity: draft
persona: all
serves: [F-LIB-3]
realizes: [F-LIB-3.UC-3]
satisfies: [F-LIB-3.AC6]
screens: [SCR-LIB-01, DLG-LIB-04]
flow: FL-LIB-04
source: [SRC-15#p29, SRC-18#p40, SRC-25#p17]
hash: d1b6fd21fe7b
pins: [definition@0.11.2, design@0.16.15]
refs: [DLG-LIB-04, SCR-LIB-01]
---

G1: Tell the owner about a better size or a mistake.
P1: The part is on a space shelf and has another owner.
T1: The member opens the part's card (SCR-LIB-01) and clicks Suggest change.
S1: The member writes what should change, and attaches a changed copy if there is one.
S2: The member clicks Send.
S3: The owner sees the suggestion on the card and opens it (DLG-LIB-04).
S4: The owner takes it over as a new version, or closes it with a reply.
X1: S1 — no text → Send is off.
O1: The suggestion is kept with the part; the part itself changes only when its owner publishes a new version.
