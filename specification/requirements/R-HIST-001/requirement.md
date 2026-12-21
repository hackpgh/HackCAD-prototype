---
id: R-HIST-001
title: Rebuild from the first changed step, reusing cached results
status: active
version: 0.10.11
rev: 1
page: REQ.HIST
slot: reqs
order: 1
source: [F-HIST-1.AC6, F-HIST-1.AC2, F-HIST-2.AC1]
constrained_by: [A-EVAL-1, A-KERN-1, M-FEAT-1, M-PART-1, ADR-6]
hash: b63897e910c8
pins: [specification@0.19.16]
refs: [A-EVAL-1, A-KERN-1]
---

C1: A-EVAL-1 MUST evaluate the steps of a body in history order, each as a pure function of its input shapes, resolved references and evaluated parameter values, returning a shape and a naming map.
C2: A-EVAL-1 MUST key each result by a hash of at least 128 bits over the step type and its version, the parameter values, the resolved references, the keys of its input shapes, the kernel adapter version and the version of the kernel.
C3: A-EVAL-1 MUST return the stored result, without calling A-KERN-1, when the key of a step is in the cache.
C4: A-EVAL-1 MUST pass the input shape on unchanged for a suppressed step and for a step whose condition is off.
C5: A-EVAL-1 MUST NOT evaluate steps of a body whose inputs did not change.
C6: A-EVAL-1 MUST give the same naming map, the same face and edge counts and a volume equal within 1e-9 (relative) for every evaluation of the same document on the same platform.
C7: A-EVAL-1 MUST limit the cache, which all projects of the app share, to 512 MB by default, dropping the least recently used results first, without changing any result.
C8: A-EVAL-1 MUST rebuild a 50-step part completely in under 1 s on the hardware floor.
C9: A-EVAL-1 MUST store a failure under the key of its step like any other result.
V1: An evaluation counter in the test build shows which steps were evaluated and which came from the cache.
