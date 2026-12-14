---
id: ADR-6
title: Stateless evaluation with a command log
status: active
version: 0.2.0
rev: 0
page: ARCH.3
slot: decisions
order: 6
hash: fed05505377d
---

D1: The document stores features and parameters, not shapes; features are pure functions cached by input hash; every change is a logged command
O1: rejected: storing shapes as the source of truth — edits would not flow through, and files would depend on the kernel version
O2: rejected: undo by copying the whole document — does not give crash replay and grows with the model
O3: rejected: features that change a shared shape in place — cannot be cached, cancelled or tested alone
C1: A feature function reads only its inputs and parameters
C2: Deleting every cached shape never changes the model
