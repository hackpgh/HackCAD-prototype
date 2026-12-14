---
id: ADR-3
title: Open CASCADE behind a kernel adapter
status: active
version: 0.2.0
rev: 0
page: ARCH.3
slot: decisions
order: 3
hash: 69f5ca879bd3
---

D1: Open CASCADE 8 is the geometry kernel, and only the kernel adapter may use it
O1: rejected: our own kernel — years of work
O2: rejected: Parasolid — paid licence, in conflict with a free MIT app
O3: rejected: Rust kernels (Fornjot, truck, BREP_kernel) — archived, incomplete or months old; watched for later
O4: rejected: SolveSpace's sketch solver in place of PlaneGCS — GPL-3.0
C1: Kernel types do not appear in features, files or the C interface
C2: Persistent names are HackCAD's own and do not depend on the kernel
