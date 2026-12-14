**Context.** The same geometry, parameters, CAM and exports must serve the desktop app now, small iPad apps and a web version later (SRC-17#p2). The kernel and the sketch solver are C++ libraries, and the first prototype ran its engine as a separate process beside Electron (SRC-15#p43).

**Decision.** HackCAD's core is one C++20 library, with no user-interface code in it, behind a C interface. Every shell calls it in the same process: commands in, events and meshes out, with one versioned schema.

**Consequences.** One language and one toolchain serve every target, and there is no binding layer to the kernel. Rules are tested without a window. Memory safety is our own job, so CI runs sanitizers and the interface is fuzzed (SRC-17#p4, SRC-17#p10). A crash in the core takes the app down with it, which is why commands are journalled and kernel errors are caught per feature. The interface is a contract: changes to it are versioned and tested.
