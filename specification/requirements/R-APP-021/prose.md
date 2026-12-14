**Requirement.** A tutorial is a data file. Each step has its text, a reason, the control to point at, and a condition on the model that decides when it is done. A step is ticked when the condition holds, no matter which way the member got there, and unticked if an undo makes it false. The control is ringed in the real window, and a hidden panel or tab is opened first. No tool is locked. If the member has done something that prevents the step, the app offers to undo to the last finished step. "Skip step" does the step for them. A tutorial that is left can be continued at the same step. A faulty tutorial file is refused with the number of the faulty step.

**Rationale.** Checking the model, not the clicks, means the member has really done it (AC4) and can explore on the way.

**Verification.** GoogleTest on the engine; Qt Test that plays a tutorial.
