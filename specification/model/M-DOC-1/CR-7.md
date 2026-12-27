---
id: M-DOC-1.CR-7
target: M-DOC-1
kind: clarification
version: 0.21.3
date: 2026-12-27
issue: "#371"
summary: "specification audit (#371): woodworking, fabrication, stock and architecture items as built; test cases backfilled; criteria linked to their clauses"
from: 5bbac461cace
to: a6134097b4e0
---

## Clauses

@ F16 insert after F15
+ stock: map · optional — the stock of the project, a copy with its ID, name and values (M-STOCK-1), from which new parts are made
@ F17 insert after F16
+ nextStock: map · optional — what the parts drawn next are made from instead of the stock of the project
@ F18 insert after F17
+ laidStock: map · optional — the sheet or board that lies at the origin and is no part
@ F19 insert after F18
+ buildOrder: list<id> · optional — the bodies in the order in which they are put together, once a member changed it; an ID of a deleted body is passed over

## Files

(none)
