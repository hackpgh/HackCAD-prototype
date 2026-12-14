**Requirement.** The hint bar always shows one sentence on what to do next, with the shortcut: "Click a face to sketch on it · S". It depends on the active tool, how far the member has got and what is selected, and it moves on within 0.1 seconds of the action being done. Every tool state and every workspace has a hint. A tool started without a selection asks for it here rather than opening an empty dialog. Empty panels say what they are for and what to do first, such as "No parts yet · Drag stock from the library". Every recommended value has a one-line reason under it. A tool may place up to three choices in the bar, such as "Select the matching one too?" (three is assumed).

Shortening and hiding hints as a member learns is R-TYPE-014.

**Rationale.** New members leave when they do not know the next step (AP-2).

**Verification.** A completeness test over the tool register, and Qt Test of the bar.
