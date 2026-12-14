**Requirement.** Ctrl/Cmd+K opens a search over every tool of every type, library items, settings and help topics. Results update within 0.1 seconds of each key. An exact name comes first, then names that start with the text, then the rest; tools that can be used now come before those that cannot. Each tool shows its shortcut, and its type or workspace if that is not the current one. Choosing a tool runs it, moving to its workspace if needed, or says what to select first. Using a tool from another type does not change the project's type or tool sets. With nothing typed, the last five tools show; with no match, "Browse all tools" is offered.

The sources describe the search (SRC-16#p4), but the plan names it in no draft. It is built with the shell because it is how every tool stays reachable from every type.

**Rationale.** Tools can be hidden only if they are easy to find.

**Verification.** Qt Test over the whole tool register.
