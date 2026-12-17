---
id: R-TYPE-012.CR-1
target: R-TYPE-012
kind: correction
version: 0.11.1
date: 2026-12-17
issue: "#38"
summary: "as built (#38): picture cards 56 x 40 px, the bar 65 px taller (70 px on macOS); compact buttons show the name; hover card under the button; toggle at the right end, hidden below 640 px; sketch bar stays compact; the offer counts the built tools on the bar; a test, not the build, checks pictures and descriptions"
from: b208ff6d8202
to: 20ae1bf14130
---

## Clauses

@ C4 edit
~ A-BLD-1 MUST fail the build when a registered tool has no picture, or no description of three to five [-words.-]{+words; in the prototype a shell test fails instead, and a tool without a picture shows the first letter of its name.+}

## Files

(none)
