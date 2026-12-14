**Problem.** When an early dimension changes, the geometry kernel builds a new solid and numbers its faces and edges again. A tool that remembers "edge 12" then rounds the wrong edge or fails. This is the best-known frustration of FreeCAD, and it teaches members not to touch finished work.

**Change.** Every step remembers the faces and edges it uses by how they were made, not by a number. After an edit each reference has one of three results. It is found, and nothing needs saying. Or the best match is clear but not certain: the step is built and marked, and the member confirms or re-picks. Or it is lost: the step is not built, says what is missing, and offers the closest match to pick.

A step that fails for any other reason behaves in the same way: the problem is on the step, the last good model stays on screen, and the error coach offers a value that works, Edit, Suppress or Undo. Nothing is deleted and nothing is moved silently.
