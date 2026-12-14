Holds the open document and is the only place that changes it. A document stores intent, not geometry: the feature graph plus parameters is the source of truth, and shapes are a disposable cache (SRC-15#p46). Every user action is a serialisable command, so undo, redo, autosave and crash replay all work from one log (SRC-15#p45).

A command names its type and arguments, is checked, then applied as a whole or not at all. The log keeps each command with the change it made and the reverse of that change, so undo is exact and unlimited across sketch and model work. Commands that belong together (one drag, one dialog OK) form a single undo step.

Readers get an immutable snapshot of the document at a revision. That is what lets the evaluator work on another thread while the user keeps editing. The modules (woodworking, electronics, CAM and so on) register their own commands here, which is how every tool stays available in every project type (SRC-15#p45).
