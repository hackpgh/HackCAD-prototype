**Requirement.** A report is built by a function with no side effects from a title, the tester's notes, the app's version and build, the operating system, the graphics card and driver, and the active workspace. The notes come first, unchanged, then a "System" section with one line per detail. A detail that cannot be found is written as "unknown". An empty title is refused, and titles stop at 256 characters, which is GitHub's limit. The report never contains the project's name, a file path, the member's name or the token. Text such as `@sam` is altered so that it notifies nobody on GitHub (assumed, as a courtesy and a safeguard).

**Rationale.** A pure function is easy to test, and it lets the preview show exactly what will be posted.

**Verification.** GoogleTest with fixed input and expected text.
