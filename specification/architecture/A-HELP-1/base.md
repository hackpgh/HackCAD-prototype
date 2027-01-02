---
id: A-HELP-1
title: Hints, error coach and tutorial engine
status: active
version: 0.2.0
rev: 0
page: ARCH.1
slot: elements
order: 24
level: component
realizes: [F-APP-4, F-TYPE-4]
hash: 37216d88d95d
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
<!-- file: prose.md -->
Teaches the app from inside it. It works out the next sensible step in one sentence for the hint bar, turns a failed feature or a refused rule into an explanation with a fix, feeds the step cards of guided mode, and runs the built-in ten-minute tutorial for each project type (SRC-15#p18, SRC-16#p5-6).

Hints and tutorials are data: text with a condition on the document and the active tool, such as "a closed region is selected and no feature is open". The component only evaluates those conditions, so wording can be changed and translated without touching code, and the same checks tell the tutorial when a step is done.

It sits in the core because all its answers depend on model state; the shell only displays them.
