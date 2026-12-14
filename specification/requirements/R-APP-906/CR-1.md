---
id: R-APP-906.CR-1
target: R-APP-906
kind: editorial
version: 0.5.0
date: 2026-12-14
issue: "#146"
summary: "audit 1 (#146): hc_save and hc_open use the .hackcad file; R-APP-003 prose"
from: fcc61e057f0d
to: 7572b74e3a28
---

## Clauses

@ meta.constrained_by
- [A-TEST-1, A-UI-1]
+ [A-TEST-1, A-UI-1, A-API-1]
@ meta.requires
- [R-APP-902]
+ [R-APP-902, R-APP-916]

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** Each tutorial step becomes one Qt Test script. It finds controls by their object name, clicks, drags and types as a person would, waits until the model has finished rebuilding, and then checks the result by asking the core. Steps of one tutorial build on each other: the script for step 5 first replays steps 1 to 4, or opens the project those steps saved. Scripts are named after tutorial and step, such as `acceptance.S7.01`, and can be run one by one or all together.
+**Requirement.** Each tutorial step becomes one Qt Test script. It finds controls by their object name, clicks, drags and types as a person would, waits until the model has finished rebuilding, and then checks the result by asking the core with `hc_query` (R-APP-916), which must exist before the scripts can read a result. Steps of one tutorial build on each other: the script for step 5 first replays steps 1 to 4, or opens the project those steps saved. Scripts are named after tutorial and step, such as `acceptance.S7.01`, and can be run one by one or all together.
 
```
