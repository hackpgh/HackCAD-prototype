**Requirement.** Every release from the beta on has signed packages: an installer for Windows 10/11 (x64 and arm64), also listed in winget; one universal, signed and notarised app for macOS 13 or later; and an AppImage, a Flatpak and a .deb for Linux (x64 and arm64). On Windows a member can install it for themselves without administrator rights, or an administrator for everyone (assumed). The packages contain everything, so no network is needed. They make `.hackcad` files open with a double-click. LGPL libraries are separate files that can be replaced, and Help ▸ About shows their licences and where to get the source. Updating or removing the app keeps projects, settings and recovery data. Checksums are published for every file.

Releases 0.1 to 0.3 are unsigned test builds and are not covered here.

**Rationale.** A security warning at the first start drives new members away, and lab administrators will not bypass one.

**Verification.** CI inspects the packages; a person installs them on clean machines.
