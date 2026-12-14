---
id: A-API-1.CR-5
target: A-API-1
kind: editorial
version: 0.5.0
date: 2026-12-14
issue: "#146"
summary: "audit 1 (#146): hc_save and hc_open use the .hackcad file; R-APP-003 prose"
from: cd87da9ac2e6
to: 1a04b90251ec
---

## Clauses

@ P15 insert after P14
+ provides: `hc_load_profiles`, `hc_profiles_text` and `hc_free_profiles` — read the project types and tool sets of the app and of a space's folder, give them as JSON and free them; they belong to no context
@ P16 insert after P15
+ provides: `hc_new_of_type`, `hc_new_project`, `hc_get_project` and `hc_get_outline` — start a project of a type with a name and tool sets, and tell its type, units, tool sets, parts and features
@ P17 insert after P16
+ provides: `hc_show_length`, `hc_read_length`, `hc_show_area`, `hc_measure_face` and `hc_measure_edge` — write and read lengths and areas in the units of the project, and measure a face or an edge of a body

## Files

(none)
