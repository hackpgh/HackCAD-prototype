---
id: A-HELP-1
title: Hints, error coach and tutorial engine
status: active
version: pending
rev: 1
page: ARCH.1
slot: elements
order: 24
level: component
realizes: [F-APP-4, F-TYPE-4]
hash: 53600f2bcf9c
refs: [A-DOC-1, A-EVAL-1, A-PROF-1, A-SOLV-1]
---

P1: provides: `hint(state)` — one sentence for the current tool and selection
P2: provides: `coach(problem)` — what went wrong, why, and one or more fixes that can be run as commands
P3: provides: guided step cards, and which tools a user no longer needs them for
P4: provides: tutorial runner — steps, completion checks and progress
U1: uses A-DOC-1 — the model state that conditions test
U2: uses A-EVAL-1 — feature failures and lost references
U3: uses A-SOLV-1 — conflicts and free directions in a sketch
U4: uses A-PROF-1 — the tutorial and guided defaults of a project type
K1: Hint, coach and tutorial text MUST be data with translatable strings, not code
K2: Every failure the core can report MUST have a coach message in plain words
K3: A suggested fix MUST NOT be applied until the user chooses it
