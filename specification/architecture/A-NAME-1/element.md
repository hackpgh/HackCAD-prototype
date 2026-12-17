---
id: A-NAME-1
title: Persistent naming
status: active
version: 0.10.15
rev: 1
page: ARCH.1
slot: elements
order: 5
level: component
realizes: [F-HIST-2, F-SKT-1, F-SKT-6]
hash: 1375e86d53ba
refs: [A-KERN-1]
---

P1: provides: `name(operation history, feature)` — a generator-path name for every new or changed face and edge
P2: provides: `resolve(reference, shape)` — exact, guessed with a similarity score, or lost
P3: provides: named features of a part — slots, holes and faces listed by the name a user sees
U1: uses A-KERN-1 — operation history and geometric measures for the similarity fallback
K1: The same inputs and parameters MUST always give the same names, on every platform
K2: A reference resolved by similarity MUST be flagged as a guess; it MUST NOT be reported as exact
K3: A reference MUST NOT be silently dropped; an unresolved one is reported lost with the feature that needs it
K4: On the naming corpus at least 95% of parametric edits MUST rebuild with every reference resolved
