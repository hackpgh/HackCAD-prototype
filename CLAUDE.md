# HackCAD — a VibeItOut prototype

Code is on this branch (`main`). The documents (definition, design, specification, the implementation site) are on `docs`, checked out at
`../HackCAD.docs`. Never edit them here, and never put code there.

- A request to build or change something: the `vibe-change` skill. It defines, designs, specifies and queues;
  the queue builds (`vibe-run`), one issue per clean session.
- A question the documents and the vault cannot answer: comment it on the issue, label it
  `needs-clarification`, move on. Answers: `vibe-answer`.
- Every issue ends with `vio commit <issue> --summary …`: docs first, then code.
- Build: `cmake -S . -B build && cmake --build build` · Test: `ctest --test-dir build`. With `VCPKG_ROOT` set the
  libraries come from vcpkg; name an installed Qt in `CMAKE_PREFIX_PATH`. A new library needs an entry in `docs/dependencies.md` first.
- Policies load on demand (`vio-policy need <topic>`).

## Status updates in GitHub Discussions

Progress is reported in the repository's Discussions, category **Status Updates** (hackpgh/HackCAD-prototype),
for people who follow the project without reading issues and commits.

- **One discussion per feature or topic**, titled `<Area>: <feature or topic>` (for example `Sketch: Dimension tool`,
  `Model: background rebuild`, `Build: Linux and Windows`). Several issues of one feature share it. Before creating
  one, look for an existing discussion on the topic in that category and post there instead.
- **When work on a feature starts**, create its discussion: what will be built and why, in plain words, the issues
  and requirements it covers, and what is left out.
- **Post an update when there is something worth knowing**, not on a schedule: a part works, a decision was made, a
  problem was found or solved, the plan changed, it is finished. A finishing post says what was built, how it works
  where that helps to understand it, how to try it, what was tested, and what is still open, with links to issues,
  commits and pages of the implementation site.
- Write for makers, not programmers; be honest about what does not work yet.
- The repository is public: no machine paths, personal names or e-mail addresses, no tokens.
- Post with `gh api graphql` (`createDiscussion`, `addDiscussionComment`); the category's ID comes from
  `repository.discussionCategories`. Who does the work posts it; a builder that cannot post says so in its report.
