---
id: UC-1
title: Change an early dimension and keep everything downstream
---

**Actor:** a member resizing a finished part.

**Precondition:** the part has steps that use faces and edges made by earlier steps.

**Goal:** change an early size without repairing the later steps.

**Outcome:** the part rebuilds with every later step on the same faces and edges as before.
