---
id: A-BLD-1.CR-2
target: A-BLD-1
kind: correction
version: 0.12.7
date: 2026-12-18
issue: "#232"
summary: "as built (#232): audit: A-BLD-1 P7 K6 the kernel's inline functions are hidden (#30); R-SKT-046 C9 TC-6 the count and the filter's words shorten (#228)"
from: 5e6446e2ca47
to: 8ca199492963
---

## Clauses

@ P7 insert after P6
+ provides: `hackcad_kernel` built with hidden inline functions (`VISIBILITY_INLINES_HIDDEN`), so that the copies of Open CASCADE's inline functions in the kernel are private to it
@ K6 insert after K5
+ `hackcad_kernel` MUST be built with `VISIBILITY_INLINES_HIDDEN`, so that no library calls the kernel's copy of an Open CASCADE inline function, which on Linux an executable would otherwise export and the dynamic linker bind to, with the sanitizers reporting a misaligned `NCollection_TListNode<int>`

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -8 +8,3 @@
 **As built.** The checks of P6 exist because three of the four systems of CI found mistakes that the Mac let pass (#179, #185). The lint is skipped where clang-tidy is not found (CMake looks on the PATH and then in Homebrew's llvm); GitHub's Linux job installs it and must run it. The checks are described on the implementation pages for the build and for CI.
+
+The kernel is built with hidden inline functions (P7, K6) because on Linux an executable exports a weak inline function when a shared library it links also defines it, and the library's calls then bind to the executable's copy; under the sanitizers, a destructor instantiated in the loft code freed the mesher's list nodes through that copy (#30).
```
