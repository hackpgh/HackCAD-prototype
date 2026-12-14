**Problem.** In most CAD tools a member who notices a mistake twenty steps later either lives with it or starts again. FreeCAD spreads the same information over a tree and several modes; direct modellers keep no history that can be edited.

**Change.** Every modelling action becomes a step in one visible, ordered history. Any step can be opened and edited, moved, or switched off, and the history can be rolled back to look at, or add to, an earlier state. Only the steps that can be affected are rebuilt, so a 50-step part rebuilds in under a second. Problems appear on the step that has them.

Conditional steps that a yes/no parameter switches on and off are a separate feature (F-PRM-4) that uses the same history.
