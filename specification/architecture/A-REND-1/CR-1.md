---
id: A-REND-1.CR-1
target: A-REND-1
kind: correction
version: 0.4.3
date: 2026-12-14
issue: 6
summary: "as built (#6): the names of the functions for drawing, picking and pictures"
from: cc9448b6c35b
to: 4b26da7ba9eb
---

## Clauses

@ P1 edit
~ provides: [-`attach(native-]{+`start(window)`+} [-window)`-]{+and `draw(scene, view)`+} — [-draws-]{+draw+} into a window the shell owns, [-and-]{+at+} [-follows its-]{+the+} size and scale{+ given with each view+}
@ P4 edit
~ provides: [-`pick(x,-]{+`pick(camera,+} [-y)`-]{+size, point)` of the scene+} — the face, edge, sketch item or part under the pointer, by name
@ P5 edit
~ provides: [-`render_image(scene,-]{+`picture(scene,+} [-camera, size)`-]{+view)`+} — off-screen pictures for history steps, thumbnails and tests

## Files

(none)
