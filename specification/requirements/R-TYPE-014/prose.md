**Requirement.** For each member and tool, HackCAD counts successful uses: a commit that is not undone straight away (definition assumed). The hint is complete for the first three uses, short for the next three, and gone after six. The step card of a tool with five or more steps becomes a single progress line after six uses; shorter cards disappear. Error messages, reasons, questions and warnings never fade. Help ▸ "Reset hints" starts the member's counts again.

**Rationale.** Guidance that does not fade gets switched off, and then it is missing for the next unfamiliar tool (SRC-16#p11).

**Verification.** GoogleTest on the counting, Qt Test on one tool.
