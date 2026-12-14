**Context.** Members must be able to change any earlier dimension and trust that the model rebuilds, undo without limit, and lose nothing in a crash (SRC-15#p2, SRC-15#p18, SRC-15#p57). Editing must stay fast while the model is recomputed.

**Decision.** A document stores intent only, as an ordered list of features with settings. Each feature is a pure function of its inputs, with results cached by input hash. Every change is a serialisable command in one log.

**Consequences.** Features can be tested one by one, results can be reused or thrown away, and work can run on other threads and be cancelled. Undo, redo, autosave and crash replay are one mechanism (SRC-15#p44-45). The same cache gives the history bar its pictures at little cost. In return, every feature function must really be pure, names for faces must be stable from the first day, and opening a file without its cache means a full rebuild, which is why rebuild time has a budget.
