**Requirement.** While a tool is open, every change of a value asks the core for a preview. Only the step being set is evaluated, on top of the stored shape before it, and the answer is a coarse mesh (within 0.5% of the body's diagonal and 20° per facet; assumed). It arrives within 100 ms for a typical edit, defined here as a body with up to 200 faces. A newer request cancels an older one. Previews never touch the document or the undo list. After Enter, the step and everything after it are rebuilt at full quality.

**Rationale.** The 100 ms are a target of the design document (SRC-15#p57). Using the cached parents is what makes it possible (SRC-15#p45).

**Verification.** Benchmarks and a check of the document revision.
