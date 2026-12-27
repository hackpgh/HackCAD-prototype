---
id: SCR-WOOD-05.CR-3
target: SCR-WOOD-05
kind: correction
version: 0.17.3
date: 2026-12-27
issue: "#371"
summary: "design audit (#371): woodworking screens, use cases and flow as built, the new criteria for measured sizes and refused cabinet sizes, the link of a printer value, decimals where a length is no whole 1/32 in, Space in Test fit"
pins: [definition@0.12.3]
from: 493503e70516
to: 62ea2aa6535b
---

## Clauses

(none)

## Files

```diff
--- a/endgrain.svg
+++ b/endgrain.svg
@@ -1 +1 @@
-<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 244 72" width="244" height="72" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="244" height="72" fill="#f1f3f5"/><svg x="8" y="14" width="57" height="30" viewBox="0 0 57 30"><rect x=".7" y=".7" width="55.6" height="28.6" fill="#c8ac8b"/><g fill="none" stroke="#8a6b4b" stroke-width="1.2"><circle cx="28.5" cy="38" r="16"/><circle cx="28.5" cy="38" r="24"/><circle cx="28.5" cy="38" r="32"/><circle cx="28.5" cy="38" r="40"/><circle cx="28.5" cy="38" r="48"/></g><rect x=".7" y=".7" width="55.6" height="28.6" fill="none" stroke="#6b7278" stroke-width="1.4"/></svg><text font-size="10" x="36" y="62" text-anchor="middle" fill="#222" >rings up</text><svg x="65" y="14" width="57" height="30" viewBox="0 0 57 30"><rect x=".7" y=".7" width="55.6" height="28.6" fill="#c8ac8b"/><g fill="none" stroke="#8a6b4b" stroke-width="1.2"><circle cx="28.5" cy="-8" r="16"/><circle cx="28.5" cy="-8" r="24"/><circle cx="28.5" cy="-8" r="32"/><circle cx="28.5" cy="-8" r="40"/><circle cx="28.5" cy="-8" r="48"/></g><rect x=".7" y=".7" width="55.6" height="28.6" fill="none" stroke="#6b7278" stroke-width="1.4"/></svg><text font-size="10" x="93" y="62" text-anchor="middle" fill="#222" >rings down</text><svg x="122" y="14" width="57" height="30" viewBox="0 0 57 30"><rect x=".7" y=".7" width="55.6" height="28.6" fill="#c8ac8b"/><g fill="none" stroke="#8a6b4b" stroke-width="1.2"><circle cx="28.5" cy="38" r="16"/><circle cx="28.5" cy="38" r="24"/><circle cx="28.5" cy="38" r="32"/><circle cx="28.5" cy="38" r="40"/><circle cx="28.5" cy="38" r="48"/></g><rect x=".7" y=".7" width="55.6" height="28.6" fill="none" stroke="#6b7278" stroke-width="1.4"/></svg><text font-size="10" x="150" y="62" text-anchor="middle" fill="#222" >rings up</text><svg x="179" y="14" width="57" height="30" viewBox="0 0 57 30"><rect x=".7" y=".7" width="55.6" height="28.6" fill="#c8ac8b"/><g fill="none" stroke="#8a6b4b" stroke-width="1.2"><circle cx="28.5" cy="-8" r="16"/><circle cx="28.5" cy="-8" r="24"/><circle cx="28.5" cy="-8" r="32"/><circle cx="28.5" cy="-8" r="40"/><circle cx="28.5" cy="-8" r="48"/></g><rect x=".7" y=".7" width="55.6" height="28.6" fill="none" stroke="#6b7278" stroke-width="1.4"/></svg><text font-size="10" x="207" y="62" text-anchor="middle" fill="#222" >rings down</text></svg>
\ No newline at end of file
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 244 72" width="244" height="72" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="244" height="72" fill="#f1f3f5"/><svg x="8" y="14" width="57" height="30" viewBox="0 0 57 30"><rect x=".7" y=".7" width="55.6" height="28.6" fill="#c8ac8b"/><g fill="none" stroke="#8a6b4b" stroke-width="1.2"><circle cx="28.5" cy="38" r="16"/><circle cx="28.5" cy="38" r="24"/><circle cx="28.5" cy="38" r="32"/><circle cx="28.5" cy="38" r="40"/><circle cx="28.5" cy="38" r="48"/></g><rect x=".7" y=".7" width="55.6" height="28.6" fill="none" stroke="#6b7278" stroke-width="1.4"/></svg><text font-size="10" x="36" y="62" text-anchor="middle" fill="#222" >up</text><svg x="65" y="14" width="57" height="30" viewBox="0 0 57 30"><rect x=".7" y=".7" width="55.6" height="28.6" fill="#c8ac8b"/><g fill="none" stroke="#8a6b4b" stroke-width="1.2"><circle cx="28.5" cy="-8" r="16"/><circle cx="28.5" cy="-8" r="24"/><circle cx="28.5" cy="-8" r="32"/><circle cx="28.5" cy="-8" r="40"/><circle cx="28.5" cy="-8" r="48"/></g><rect x=".7" y=".7" width="55.6" height="28.6" fill="none" stroke="#6b7278" stroke-width="1.4"/></svg><text font-size="10" x="93" y="62" text-anchor="middle" fill="#222" >down</text><svg x="122" y="14" width="57" height="30" viewBox="0 0 57 30"><rect x=".7" y=".7" width="55.6" height="28.6" fill="#c8ac8b"/><g fill="none" stroke="#8a6b4b" stroke-width="1.2"><circle cx="28.5" cy="38" r="16"/><circle cx="28.5" cy="38" r="24"/><circle cx="28.5" cy="38" r="32"/><circle cx="28.5" cy="38" r="40"/><circle cx="28.5" cy="38" r="48"/></g><rect x=".7" y=".7" width="55.6" height="28.6" fill="none" stroke="#6b7278" stroke-width="1.4"/></svg><text font-size="10" x="150" y="62" text-anchor="middle" fill="#222" >up</text><svg x="179" y="14" width="57" height="30" viewBox="0 0 57 30"><rect x=".7" y=".7" width="55.6" height="28.6" fill="#c8ac8b"/><g fill="none" stroke="#8a6b4b" stroke-width="1.2"><circle cx="28.5" cy="-8" r="16"/><circle cx="28.5" cy="-8" r="24"/><circle cx="28.5" cy="-8" r="32"/><circle cx="28.5" cy="-8" r="40"/><circle cx="28.5" cy="-8" r="48"/></g><rect x=".7" y=".7" width="55.6" height="28.6" fill="none" stroke="#6b7278" stroke-width="1.4"/></svg><text font-size="10" x="207" y="62" text-anchor="middle" fill="#222" >down</text></svg>
\ No newline at end of file
```
