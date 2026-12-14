---
id: A-FILE-1.CR-1
target: A-FILE-1
kind: correction
version: 0.4.2
date: 2026-12-14
issue: 5
summary: "as built (#5): a newer file is saved with its version kept, as R-APP-006 C5 says; no shape cache yet"
from: d5b575657ce7
to: 28c57140a5d2
---

## Clauses

@ P4 edit
~ provides: shape cache — store and fetch a shape by its input [-hash-]{+hash; not built, it comes with A-EVAL-1+}
@ K4 edit
~ A file with a newer [-major -]format version MUST [-NOT-]{+open+} [-be-]{+only+} [-overwritten;-]{+after the member confirms, and MUST keep its format version and everything unknown when+} it [-opens-]{+is+} [-read-only with a message-]{+saved+}

## Files

(none)
