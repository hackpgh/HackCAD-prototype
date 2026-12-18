---
id: F-TYPE-1
title: Project type at creation, switchable, Show all tools
status: active
version: 0.7.0
rev: 2
page: FEAT.TYPE
slot: features
order: 1
source: [SRC-38, SRC-39, SRC-15#p4, SRC-15#p5, SRC-15#p6, SRC-15#p19, SRC-18#p29, SRC-18#p30]
requires: [F-TYPE-2]
hash: e6884ffed6f4
pins: [definition@0.3.1]
refs: [UC-1, UC-2]
---

G1: The app starts out fitted to what the member is making, without ever locking a tool away.
C1: Creating a project asks what the member is making: Woodworking, 3D print, Electronics or Machining (PT-1). Must.
C2: The type sets the starting units, tools, library shelves, drawing style and export choices (PT-1). Must.
C3: The type can be changed at any time without changing the model (PT-1). Must.
C4: Every tool can be reached from every type (PT-1). Must.
C5: Extra tool sets can be added when the project is created or later, without changing its type (TU-1). Must.
C6: The common modelling tools, sketch, extrude, revolve, sweep, loft, fillet and chamfer, hole, pattern, combine and measure, are at hand in every type without showing all tools, ahead of the type's own tools (SRC-38). Must.
AC1: Choosing 3D print, naming the project and creating it opens an empty project in millimetres (SRC-25#p2, step 1) (UC-1).
AC2: Choosing Woodworking gives inch fractions and the Lumber, Sheet goods and Hardware shelves (SRC-26#p2, step 1) (UC-1).
AC3: Switching the type of a finished project changes no dimension, feature or body (UC-2).
AC4: A tool belonging to another type can be found and used in fewer than three actions (UC-2).
AC5: Adding Motion and Electronics to a 3D print project adds their tools and shelves and leaves the type as 3D print (SRC-24#p2, step 1) (UC-1).
AC6: In a new Woodworking project with nothing selected and all tools not shown, Sketch, Extrude, Revolve, Fillet, Hole and Pattern are offered before the woodworking tools, and the same tools are offered in a 3D print, Electronics and Machining project (UC-1). (SRC-38)
N1: Text is the type's own tool in Woodworking, for CNC toolpaths, and in 3D print; it is not common to every type, and Shell stays with 3D print only (SRC-39).
