**Requirement.** When a project uses tool sets, a switcher at the left of the Model toolbar shows "Model" and each set, with the current one filled. Choosing a set changes the tools and the library shelves, never the workspace tab. The toolbar offers only tools that can use what is selected, in the order the project type gives; with nothing selected it shows the type's starting tools. A flat face, for example, offers Sketch, Push-pull, Fillet and Hole. A tool in use stays visible until it ends. Tools that do not fit go into a "More ▾" menu. Every tool declares once what it can work on, and the toolbar, menus, command search and hints all use that declaration.

**Rationale.** The camera slider review found that members lost their way when the toolbar changed with no visible control (UF-11).

**Verification.** Qt Test with the shipped tools and a test tool.
