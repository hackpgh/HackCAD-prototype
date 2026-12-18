---
id: SRC-38
title: "Developer note: testing a woodworking project: second dimension, clicking a sketch in 3D, rule hover, a ground grid, common tools, sketch on a base plane (2026-12-18)"
recorded: 2026-12-18
---

> Testing with recent build.  Woodworking project type, sketch mode.  
>
> A shape that is already dimensioned should not allow a second dimension since it could create conflicting constraints.  
> In 3d view after finish sketch, shetch appears when selected on left panel.  
> Clicking the sketch in the view deselects it.  This is confusing.
> In sketch view, highlighting the hovered constraint works, but it needs a more visible highlight; too subtle to easily notice right now.
> 3D view should show a grid on the XY plane so that there is a simple visual reference for a user to know the approximate sketch size.
> A number of tools are only available when "Show all tools" is selected, but should be available as common tool set for all types.  Extrude, sketch, fillet, repeat for example.
> The "sketch draw on a plane" tool  requires a selection.  This prevents user from adding sketch to one of the base planes.
