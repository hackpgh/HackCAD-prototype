---
id: M-PART-1.CR-1
target: M-PART-1
kind: revision
version: pending
date: 2026-12-26
issue: "#75"
summary: "as built (#75): cut from stock with grain, live arrow, and kerf and grain from the space's saw profile"
from: af1d633ae9fb
to: fe5c71bedc0c
---

## Clauses

@ F4 replace
- grain: enum · optional — along length, along width or none, for parts cut from wood
+ grain: enum · optional — length or width, for a part cut from a stock; kept on the step `stock_cut` that the part starts with, when nobody picks one it is made with that of the stock, and a material without grain gets none

## Files

(none)
