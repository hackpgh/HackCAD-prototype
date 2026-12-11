# HackCAD

Cross-platform desktop app (Qt 6, C++) — app, macos, linux, windows on qt. Language: cpp.

| | |
|---|---|
| Build | `cmake -S . -B build && cmake --build build` |
| Test | `ctest --test-dir build` |
| Implementation site | `../HackCAD.docs` (the `docs` branch, a worktree) |
| Specification | pinned in `.specitout/sdd.json` |

Structure, conventions and mandated practices: the policies `impl-common`, `impl-app`, `impl-qt`, `impl-macos`, `impl-linux`, `impl-windows` (`vio-policy show <topic>`).
