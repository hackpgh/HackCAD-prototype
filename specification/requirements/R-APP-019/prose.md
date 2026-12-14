**Requirement.** A library or update package is installed only if its signature is valid for a key built into the app or added by the space's admin. An unsigned or changed package, or one with an unknown key, is refused with the reason, and what is installed stays as it was. Templates may hold data only. A package that contains a script, an executable or a link that leads outside it is refused. Installation is all or nothing. An older package than the installed one needs the admin's confirmation (assumed, to prevent an accidental downgrade).

This applies to packages. Templates that members publish to the space library are files on a shared drive and belong to F-LIB-3.

**Rationale.** Packages pass through shared drives and USB sticks in a makerspace, so their origin must be checked by the app itself (SRC-15#p58).

**Verification.** GoogleTest with test keys.
