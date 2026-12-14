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
