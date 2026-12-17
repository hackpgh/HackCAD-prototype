**Requirement.** CI builds the core, without the Qt app, for two targets that HackCAD will need after 1.0. For Apple devices it packs `HackCADCore.xcframework` with macOS, iPadOS and simulator versions, and runs the core tests in an iPad simulator. For the web it builds with Emscripten and runs the core tests under Node. Both are smoke builds: they show at once when a change would shut these targets out. They are not part of a stage's exit, so a failure is shown as a warning and does not turn the push red.

**Rationale.** Small iPad apps and a web version will use the same core (SRC-17#p2). Building them on every change is cheap insurance that they "never rot" (SRC-17#p11). On iPadOS the libraries are linked statically, which the review accepts because HackCAD's source is public (SRC-17#p6). The review's open point, the size of Open CASCADE as WebAssembly, is measured here.

**Verification.** CI produces both builds and runs the tests on both; a small Swift program calls the C interface from the framework.

**As built** (#158). Under Node the `wasm` build cannot start a second program, so three tests, `session.a_second_window_is_not_a_crash`, `session.killed_at_a_random_moment` and `files.a_killed_save_harms_nothing`, are skipped there and named in the summary; C3 is met for the others. Whether C3 may except them is not decided. Two tests fail under Node on a Mac only, since macOS answers the deletion of a folder differently from Linux; GitHub has not run the job yet. The requirement stays partial.

- TC-4 (Python): The summary names what failed or was skipped.
