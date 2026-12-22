---
id: R-APP-020
title: Works offline and sends nothing unasked
status: active
version: 0.2.0
rev: 0
page: REQ.APP
slot: reqs
order: 20
source: [F-APP-5.AC2, F-APP-5.C2, SRC-15#p57]
constrained_by: [A-UI-1, A-RPT-1]
design: [DLG-SHELL-03.E6]
hash: d2a3891e89c5
pins: [specification@0.12.6]
---

C1: A-UI-1 MUST make network requests only through the report sink of A-RPT-1 and the update check; no other component may open a connection.
C2: A-UI-1 MUST provide every function other than sending a problem report and checking for updates with no network, and without an account.
C3: A-UI-1 MUST keep the update check off until the member turns it on, and send nothing with it except the app version and system type.
C4: A-UI-1 MUST NOT collect usage data.
C5: A-UI-1 MUST open web addresses, such as a datasheet link, only when the member clicks them, in the system's browser.
V1: A full tutorial run with network access blocked behaves the same as with it.
<!-- file: TC-1.md -->
---
id: TC-1
title: Only two modules can use the network
verifies: [C1]
---

CI script.

**Given** the built libraries on each system, with the modules of the report sink and the update check set apart.
**When** the imported symbols of all other HackCAD modules are listed.
**Then** none is a socket, DNS or HTTP function.
<!-- file: TC-2.md -->
---
id: TC-2
title: Nothing is sent by default
verifies: [C2, C3, C4]
---

CI on Linux, in a network namespace that records every connection attempt.

**Given** a new member profile.
**When** the acceptance scripts of the Gridfinity tutorial (S7) run from start to finish; then the update check is turned on and the app is restarted.
**Then** the scripts pass with zero connection attempts; afterwards there is exactly one request, containing only the app version and system type.
<!-- file: TC-3.md -->
---
id: TC-3
title: Links only on a click
verifies: [C5]
---

Qt Test with a fake browser handler.

**Given** a library part with a datasheet link.
**When** the part is inserted and selected, and then its link is clicked.
**Then** the handler is called once, only after the click, with that address.
<!-- file: prose.md -->
**Requirement.** HackCAD works fully without a network and without an account. Only two things use the network, and only when the member asks: sending a problem report, and checking for updates. The update check is off until turned on, and sends only the app version and the kind of system. HackCAD collects no usage data. Links, such as a datasheet, open in the system's browser when clicked. No other part of the app opens a connection.

The sources allow telemetry if a member opts in. None is planned, so none is built. The update check is assumed from "update packages are signed".

**Rationale.** Lab computers may be offline, and the project promises no account and no tracking (SRC-15#p1, SRC-15#p57).

**Verification.** A symbol check on the libraries, and tutorial scripts run in a sandbox without a network.
