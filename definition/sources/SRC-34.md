---
id: SRC-34
title: "Developer note: viewport navigation, axis widget, toolbar text size, collapsible tool sets (2026-12-14)"
recorded: 2026-12-14
---

> 3d viewport - a common complaint in cad software is the fixed viewpoints.  the current orientation widget is useful, but having a third option for free rotation that shows a blender-style widget would be helpful in cases with complex objects.  A pan tool would also be beneficial.  Using scroll to rotate is counterintuitive since in most applications scroll means zoom.  A compromise would be to use option key (or equivalent on win/linux) when scrolling to do rotation, with default being zoon.  Control+scroll for pan also would be good to have when working with a trackpad - midddle button drag for pan is pretty standard but not all systems have them (not sure how a middle press woud be emulated on a mac trackpad).  Look into how Fusion handles pan vs zoom.  Texts for tools above the viewport are too small, they are difficult to read on retina laptop screen.  May be a scaling issue with the high resolution display.  When multiple craft toolsets are enabled and toolbar overflows, being able to collapse each would be an easy way to free up space and keep the one the user is interested in visible.
>
> (Asked: the cube and the axis widget side by side, or one at a time?) One at a time: a small button under it switches between the view cube and a Blender-style axis widget, and the choice is remembered for the member.
>
> (Asked: free rotation everywhere, or only on the axis widget?) Only when dragging the axis widget. Middle-drag, Option+scroll and trackpad orbit keep the model's up direction vertical. Clicking an axis ball turns to that axis view, as cube faces do.
>
> (Asked: scroll and trackpad mapping?) A plain wheel or two-finger drag zooms at the pointer; Option (Alt on Windows and Linux) with scroll or a two-finger drag orbits; Control with scroll or a two-finger drag pans; a pinch zooms. The middle-button mapping, SketchUp style and Fusion style, stays as it is.

Background gathered on 2026-12-14: Fusion on a Mac trackpad pans with a two-finger drag, orbits with Shift and a two-finger drag, and zooms with Control and a two-finger drag or a pinch; with a mouse it pans with the middle button, orbits with Shift and the middle button, and zooms with the wheel (Autodesk Fusion support forum threads, such as "Mac trackpad zooming control two finger gesture delayed"). Users there ask for one default plus modifier keys, because every trackpad gesture is a two-finger one. Blender offers "Emulate 3 Button Mouse", where Alt (or the OS key) with the left button acts as the middle button, and notes that some touchpads give a middle click with a three-finger tap (Blender 4.3 manual, Preferences › Input). macOS has no built-in middle click on a trackpad. macOS Accessibility zoom can be set to use Control with scroll (off by default); when it is, macOS takes that gesture before any app.
