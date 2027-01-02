**Requirement.** For each member and tool, HackCAD counts successful uses: a commit that is not undone straight away (definition assumed). The hint is complete for the first three uses, short for the next three, and gone after six. The step card of a tool with five or more steps becomes a single progress line after six uses; shorter cards disappear. Error messages, reasons, questions and warnings never fade. Help ▸ "Reset hints" starts the member's counts again.

**As built (#140).** Commands that follow each other while a tool stays on are one use, and taking all of them back as the next action takes the use back; doing them again returns it. Changing an existing step with its tool counts as a use. A tool that never changes the document, such as Measure, has no successful use and keeps its full hint. After six uses a tool that still waits for its first click keeps the short form, as an empty hint row would leave the member with a tool that does nothing. With guided mode off nothing changes: only such a hint shows, in full. The count is kept in the member's profile, never in the project, and is read when the tool starts, so a hint does not change its form while the tool is on.

**Rationale.** Guidance that does not fade gets switched off, and then it is missing for the next unfamiliar tool (SRC-16#p11).

**Verification.** Two Qt Tests on the counting, the hints and the cards.
