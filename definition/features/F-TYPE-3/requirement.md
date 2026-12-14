---
id: F-TYPE-3
title: Workspace tabs and tool sets
status: active
version: 0.2.0
rev: 0
page: FEAT.TYPE
slot: features
order: 3
source: [SRC-15#p21, SRC-15#p23, SRC-15#p34, SRC-15#p35, SRC-16#p2, SRC-16#p3, SRC-16#p4, SRC-16#p33, SRC-18#p29]
requires: [F-TYPE-1]
hash: de737ec4f0e4
---

G1: Members always know where they are and which tools are showing, in one window that never rearranges itself.
C1: One project has the workspaces Model, Assembly, Drawing and CAM; Print is added in 3D print projects or once any body is to be printed (TU-1). Must.
C2: Changing workspace never loses the selection, undo history or unsaved work. Must.
C3: When tool sets are on, the member can see which group of tools is showing and change it; doing so never changes the workspace (UF-11). Must.
C4: Only the tools that apply to the current selection are offered, in the order of the project type. Must.
C5: Any tool, part, setting or help topic can be found by typing its name. Must.
AC1: A new Machining project has four workspaces; marking a body for printing adds Print (UC-1).
AC2: In a project with Motion and Electronics on, the member can see which of Model, Motion and Electronics is showing and change it (SRC-27#p19, step 18) (UC-2).
AC3: A face selected in Model is still selected after going to CAM and back, and undo still works (UC-1).
AC4: With a flat face selected, the tools offered include sketch, push-pull, fillet and hole, and no tool that cannot use a face (UC-1).
AC5: Typing "gear" finds the gear pair tool in any project type (UC-2).
