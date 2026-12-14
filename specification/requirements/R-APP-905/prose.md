**Requirement.** One more CI job, on Linux, runs the core tests with the address and undefined-behaviour sanitizers; any finding fails the job. CI also writes two reports: line coverage of the core, shown next to the target of 85%, and the list of files, classes and functions that have no Doxygen comment. The reports are for reading. A low number does not fail a build.

**Rationale.** The core is C++, and memory errors are its main language risk (SRC-17#p4, SRC-17#p10). The V1 plan made 85% coverage and comments part of the definition of done (SRC-29#p1); the confirmed plan keeps them as reports and leaves turning them into gates to the developer (plan section 5).

**Verification.** A trial branch with a read past the end of an array fails the sanitizer job. A trial branch with uncovered, uncommented code stays green and both reports show it.
