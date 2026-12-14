Teaches the app from inside it. It works out the next sensible step in one sentence for the hint bar, turns a failed feature or a refused rule into an explanation with a fix, feeds the step cards of guided mode, and runs the built-in ten-minute tutorial for each project type (SRC-15#p18, SRC-16#p5-6).

Hints and tutorials are data: text with a condition on the document and the active tool, such as "a closed region is selected and no feature is open". The component only evaluates those conditions, so wording can be changed and translated without touching code, and the same checks tell the tutorial when a step is done.

It sits in the core because all its answers depend on model state; the shell only displays them.
