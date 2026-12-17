---
id: A-NAME-1
title: Persistent naming
status: active
version: 0.2.0
rev: 0
page: ARCH.1
slot: elements
order: 5
level: component
realizes: [F-HIST-2, F-SKT-1, F-SKT-6]
hash: da6e64cc1fd7
---

P1: provides: `name(operation history, feature)` — a generator-path name for every new or changed face and edge
P2: provides: `resolve(reference, shape)` — exact, guessed with a similarity score, or lost
P3: provides: named features of a part — slots, holes and faces listed by the name a user sees
U1: uses A-KERN-1 — operation history and geometric measures for the similarity fallback
K1: The same inputs and parameters MUST always give the same names, on every platform
K2: A reference resolved by similarity MUST be flagged as a guess; it MUST NOT be reported as exact
K3: A reference MUST NOT be silently dropped; an unresolved one is reported lost with the feature that needs it
K4: On the naming corpus at least 95% of parametric edits MUST rebuild with every reference resolved
<!-- file: prose.md -->
Gives faces and edges names that survive a rebuild, so a fillet still finds its edge after an earlier dimension changes. A name is the path that made the face or edge: feature ID, sketch entity ID and role, such as `extrude-7/line-3/side` (SRC-15#p45).

References in the document store these names. After a rebuild the resolver first looks for the same name. If it is gone or ambiguous, the resolver looks for the closest match by geometry and marks the reference as a guess, so the user is told; if nothing is close enough, the reference is reported lost and the repair screen lets the user pick again. This is the biggest technical risk in the project (SRC-15#p60-61), so it is tested on a growing set of saved models: every tutorial step is stored, an upstream value is changed, and all references must still resolve (SRC-29#p7).

Names are built from the operation history the kernel adapter returns. OCCT's own naming framework is not used, because HackCAD's names must also work without a kernel-specific document.
