---
requirement: R-APP-019
title: Library and update packages are verified
status: partial
version: 0.2.0
date: 2026-12-22
issue: 138
---

# R-APP-019 — Library and update packages are verified

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2026-12-22 | partial | #138 | core::library package (install_package, recover_packages): a zip with package.json and top-level JSON templates plus a 'HackCAD signature 1' line, ECDSA P-256/SHA-256 checked with platform crypto (Security on macOS, CNG on Windows, libcrypto on Linux; shell package_signature); keys built in (none yet) or in <space>/keys; refuses unsigned, changed, unknown-key, non-JSON or path-escaping content and an older version unless confirmed, naming the reason; installs by staging and renaming, all or nothing; part.cpp reads installed packages; tools/sign_package.py signs; library_package tests. Not met: no screen to install a package or confirm an older one, recover_packages not called at start, the Windows and Linux verifiers proven only on GitHub | [Library parts and the Library rail](../narrative/architecture/library.md) |
