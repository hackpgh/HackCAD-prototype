---
id: SCR-SHELL-03
title: Command search
status: active
version: 0.1.0
rev: 0
maturity: draft
area: SHELL
serves: [F-TYPE-3, F-TYPE-1 (E2 I2), F-TYPE-5 (E2)]
satisfies: [F-TYPE-3.AC5, F-TYPE-1.AC4]
over: SCR-SHELL-02
source: [SRC-16#p4, SRC-16#p35, SRC-18#p30, SRC-15#p33]
hash: a8859cc7f87b
pins: [definition@0.2.0]
---

E1: Search field | typed by the member | has the focus; placeholder "Search tools, parts, settings, help"
E2: Results in the groups "Tools", "Library", "Settings", "Help" | every tool of every type, library items, settings, help topics | each tool shows its picture, name, few-word description and shortcut; tools of another type also show that type's name
E3: Reason line on a tool that cannot run now | the tool's selection rule | such as "Select an edge first"
S1: state nothing typed: → the last five tools the member used, under "Recent"
S2: state no match: → "Nothing matches “‹text›”" and "Browse all tools"
S3: state tool needs a selection: → choosing it starts the tool, and the hint bar asks for the pick
I1: entry: Ctrl/Cmd+K, or a click on SCR-SHELL-02.E3
I2: Up and Down move through results; Enter runs the highlighted one; Esc closes and returns the focus
I3: results update with each character; common names from other programs also match, such as "round" for Fillet and "push" for Extrude
A1: the number of results and the highlighted result are announced as they change
<!-- file: prose.md -->
The way to reach any tool from any project type. Members who know what they want, but not where it lives, type its name; the result also teaches the shortcut. Matching names from other programs is an assumption that helps members arriving from SketchUp or Fusion.
