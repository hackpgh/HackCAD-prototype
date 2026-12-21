---
id: R-PRM-003
title: Values follow each other, and loops are refused
status: active
version: 0.8.6
rev: 3
page: REQ.PRM
slot: reqs
order: 3
source: [F-PRM-1.C5, F-PRM-1.AC1, F-PRM-1.AC5, F-PRM-1.AC6]
constrained_by: [A-EVAL-1, A-PRM-1]
requires: [R-PRM-001]
design: [SCR-PARAM-02.S3]
hash: 84142fa16019
refs: [A-EVAL-1, A-PRM-1]
pins: [specification@0.19.16]
---

C1: A-PRM-1 MUST evaluate parameters in the order of their dependencies, whatever their order in the list.
C2: A-PRM-1 MUST evaluate again, after a change, only the parameters and fields that depend on it directly or indirectly.
C3: A-PRM-1 MUST refuse a formula that would depend on its own parameter, and name the loop from the edited parameter back to itself, such as "a → b → a".
C4: A-PRM-1 MUST change no value when it refuses a loop.
C5: A-EVAL-1 MUST rebuild the features whose values have changed, and no feature before the first of them.
C6: A-PRM-1 MUST evaluate 500 parameters in under 5 ms on the hardware floor.
C7: A-PRM-1 MUST keep a new value that makes a feature fail, and leave the failure to be shown on that feature.
C8: A-PRM-1 MUST evaluate a chain of parameters of any length on a thread with a stack of 512 KB.
C9: A-PRM-1 MUST name of a loop of more than 20 parameters the first ten and the last one, and say how many it leaves out.
V1: Chains, shared uses and loops of one, two and five names are built, and the evaluated set is read after each change.
