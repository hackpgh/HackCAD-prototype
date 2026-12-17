---
title: Development process
---

# How the prototype is developed

HackCAD is built as a **VibeItOut prototype**: rapid prototyping, with the code written largely by AI
agents under a queue, followed later by a proper rebuild. The README explains why: the scope is large, the
project has no supporting dev team, and a prototype comes first (README, "Development Status").

## The flow

A prototype runs **prompt, define, design, specify, queue, build, documents as built**. No step waits for
an approval (policy `vibe-flow`).

1. **Prompt.** The developer states an intent: a feature, change, bug, refactor or a question. A question
   is answered in conversation; the chat session never writes code.
2. **Define.** Features and acceptance criteria are written (the definition tier).
3. **Design.** What changes in how a person uses the product: use cases, flows and screens, each citing
   the features it serves (the design tier, because HackCAD has a UI).
4. **Specify.** Requirements, with test cases for each (the specification tier).
5. **Queue.** The work is filed as issues. Each issue quotes the prompt verbatim.
6. **Build.** A fresh implementer agent takes each issue: it writes the failing tests first, then the code
   until they pass.
7. **Documents as built.** Afterwards the implementer corrects the documents to match the code and updates
   the implementation pages (these `Architecture` and `Learn` pages belong to that tier).

The key rule: **once built, the code is the truth**. The documents describe it and are brought in line with
it. This is rapid prototyping with periodic cleanup, not a specification the code must satisfy.
An issue is done only when the project's tests pass and the document checks pass on every tier.

## Following progress

Progress is reported in the repository's GitHub Discussions, in the category **Status Updates**: one discussion per feature or topic,
opened when the work starts and updated when there is something worth knowing. The rules for writing them are in `CLAUDE.md` of the code.
The requirements and what implemented them are in [Requirements status](../requirements-status.md).

## Where things live

| What | Where |
|---|---|
| Code | The `main` branch of the repository |
| Definition, design, specification, implementation documents | The `docs` branch, checked out beside the code as the worktree `HackCAD.docs`, with one `site.yml` for all tiers |
| Implementation narrative pages (including Learn) | `implementation/narrative/` on the docs branch; the ledger of what implemented which requirement is under `implementation/ledger/` |
| Issues and the queue | GitHub (the project's forge) |
| The published site | GitHub Pages (README, "Documentation") |
| Proposal documents | `designdocs/` on `main` (PDF files) |

Documents are never written on `main`, and code is never written in the docs worktree.

## The proposal documents and the prototype

The proposal documents (Design Document, UX Design, Reference Guide, tutorials, V1 Implementation Plan and
Feasibility Review) came first. They contain the intended design and nine mock tutorials used to test
workflows. The V1 plan splits the work into 18 iterations (Electronics is split into 14a and 14b), each
ending when its tutorial steps run end to end on all three platforms (Implementation plan, p1). In the
prototype the queue plays a similar role, with the plan's iterations as a guide; where the code differs
from the proposals, the documents are corrected rather than the code.

## After the prototype: graduation and rebuild

A prototype is not converted into the product. When the developer decides it is ready, **graduation**
freezes it and creates new SpecItOut repositories, each with a proper technical specification and a cleaned
up architecture, for a **production rebuild** suitable for long-term maintenance (README, "Development
Status"). The prototype stays as it was, preserved for reference.
