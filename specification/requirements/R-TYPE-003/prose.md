**Requirement.** The start screen appears when HackCAD starts without a file and when a project is closed. It asks "What are you making?" with one card per type. Nothing is selected at first, and Create waits until a type is chosen. Choosing a type sets its usual units, until the member chooses units themselves. Below are the tool sets the type does not already include. An empty name becomes "untitled" (assumed). Names that cannot be used as a file name on every system are refused as they are typed. Create, Enter or a double-click on a card opens an empty project in the Model workspace.

**Rationale.** This is step 1 of every tutorial and the first impression of the app.

**Verification.** Qt Test scripts of step 1 for three tutorials.
