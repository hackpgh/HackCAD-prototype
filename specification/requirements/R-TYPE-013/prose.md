**Requirement.** Tools with several steps, such as joinery, splitting for the bed and CAM operations, show a numbered card at the top of the properties panel while guided mode is on. Done steps are ticked and the first open one is marked. A step is ticked when its result is there, in whatever order, and unticked when it is undone. The card only informs; it never locks a field. The one-line reasons under recommended values stay, even with guided mode off.

How the card shrinks with experience is R-TYPE-014.

**Rationale.** A list of steps shows a newcomer how far they are, which single hints cannot (PT-2).

**Verification.** A check over the tool register and a Qt Test.
