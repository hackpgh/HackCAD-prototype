**Requirement.** The same document always produces byte-identical JSON: fixed key order, one entry per feature, UTF-8, and line feeds. Numbers are written so that they read back as exactly the same value, always with a decimal point, whatever the system language. Fields and archive entries that this version does not know are kept and written back in place. Saving writes a temporary file beside the project and swaps it in only when complete. If saving fails because the disk is full, the file is locked or permission is missing, the existing file stays as it was and the reason is reported.

Known fields come in alphabetical order, and fields that are not known take their place among them. Numbers are read as 64-bit floating point, so an unknown whole number above 2^53 would lose digits.

The operating system may let a file be replaced that is write-protected itself, so HackCAD first asks whether it may write to the file.

**Rationale.** Projects live well in version control only if a small change makes a small difference (SRC-15#p48). Keeping unknown data protects files shared between members on different versions.

**Verification.** GoogleTest compares bytes, injects unknown fields and simulates failures.
