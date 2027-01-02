**Requirement.** Tools with several steps, such as joinery, splitting for the bed and CAM operations, show a numbered card at the top of the properties panel while guided mode is on. Done steps are ticked and the first open one is marked. A step is ticked when its result is there, in whatever order, and unticked when it is undone. The card only informs; it never locks a field. The one-line reasons under recommended values stay, even with guided mode off.

How the card shrinks with experience is R-TYPE-014.

**As built (#140).** A "tool" is an entry of the tool register, which is what the toolbar and the search start. A step about a pick is done while the pick is there. A step about a field is done once the member has set the field and its value can be used; a value that HackCAD filled in and the member left alone keeps the step open, as nobody can tell whether it was looked at. Opening an existing step of the history shows no card. Where the list would take more than a quarter of the panel, its progress line stands in for it, and a click opens the list. Drawing tools in a sketch, cuts of a milling job, tools on a board page and assembly panels are not in the register and have no list.

**Rationale.** A list of steps shows a newcomer how far they are, which single hints cannot (PT-2).

**Verification.** Two Qt Tests, one of them over the tool register.
