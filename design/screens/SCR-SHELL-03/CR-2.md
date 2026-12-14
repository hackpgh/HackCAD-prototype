---
id: SCR-SHELL-03.CR-2
target: SCR-SHELL-03
kind: revision
version: 0.4.7
date: 2026-12-14
issue: 9
summary: "as built (#9): shelves are found, workspace names, every typed word counts, Browse all tools lists by craft"
pins: [definition@0.3.0]
from: 116f2b9661ea
to: 31fc6ae6e35d
---

## Clauses

@ E2 edit
~ Results in the groups "Tools", "Library", "Settings", "Help" | every tool of every type, library{+ shelves and+} items, settings, help topics | each tool shows its picture, name, few-word description and shortcut; tools of another type also show that type's [-name-]{+name, and tools of another workspace that workspace's+}
@ S2 edit
~ state no match: → "Nothing matches “‹text›”" and "Browse all [-tools"-]{+tools", which lists every tool by craft+}
@ I3 edit
~ results update with each [-character;-]{+character, and have every word that was typed;+} common names from other programs also match, such as "round" for Fillet and "push" for Extrude

## Files

(none)
