---
title: HackCAD Specification
spec_version: 0.1.0
status: draft
updated: 2026-01-01
page_id: HOME
---

# HackCAD Specification

The specification says **exactly** what the software must do and how it is put together. The [definition](../definition/index.md) says why a feature exists and for whom; the [design](../design/index.md) shows how a person uses it; this part turns both into statements that can be built and tested. If you write code for HackCAD, this is the part to follow.

## The system in one minute

HackCAD is one core with thin shells around it. The core holds the document, solves sketches, builds solids and makes every export and toolpath. It is written in C++ and has no user interface. The desktop app, written with Qt, sends it commands such as "extrude this sketch by 5 mm" and receives events and meshes to draw. Between the two is a small C interface, and nothing else crosses it.

Three ideas explain most of the rest:

- **A file stores intent, not shapes.** The document is a list of steps and named values; the shapes are rebuilt from it.
- **Every step is a pure function.** The same inputs always give the same result, so results can be cached, cancelled and tested one by one.
- **Every change is a command in a log.** Undo, autosave and recovery after a crash all use that log.

## What is here

| Page | What it holds | ID |
|---|---|---|
| [Elements](architecture/elements.md) | The components: what each offers, what it uses and what it must never do | `A-` |
| [Data model](architecture/model.md) | What a document, part, sketch, joint, job or board consists of | `M-` |
| [Decisions](architecture/decisions.md) | The main technical choices, the alternatives turned down, and the cost of each | `ADR-` |
| Requirements, one page per area | What the software must do, for example [Sketching](requirements/skt.md) or [CAM](requirements/cam.md) | `R-` |

Requirements about the build, testing, speed and releases are at the end of [App and documents](requirements/app.md), from R-APP-901.

## How to read a requirement

Each requirement describes one behaviour in three parts: what must happen, why, and how we know it works. Behind the page it is stored as numbered clauses with test cases, and code and tests cite those clauses (R-APP-907.C3 is clause 3 of requirement R-APP-907).

- **MUST** means it is required, **SHOULD** means there has to be a good reason not to, and **MAY** means it is optional.
- A requirement names the component that does the work, such as A-SOLV-1, the sketch solver.
- It cites the features it serves, and the screens if it has any.
- Where the source documents gave no number and a test needed one, the text says **assumed**. Those numbers can be changed if trying them out shows a better one.

New to the code? Read the elements page from the top, then the decisions, then the requirements of the area you will work in. What has been built so far is described in the [implementation](../implementation/index.md) pages. The [change history](meta/change-history.md) lists every version.

## Revision history

| Version | Date | Change |
|---|---|---|
| 0.1.0 | 2026-01-01 | Initialized |
