**Requirement.** HackCAD works fully without a network and without an account. Only two things use the network, and only when the member asks: sending a problem report, and checking for updates. The update check is off until turned on, and sends only the app version and the kind of system. HackCAD collects no usage data. Links, such as a datasheet, open in the system's browser when clicked. No other part of the app opens a connection.

The sources allow telemetry if a member opts in. None is planned, so none is built. The update check is assumed from "update packages are signed".

**Rationale.** Lab computers may be offline, and the project promises no account and no tracking (SRC-15#p1, SRC-15#p57).

**Verification.** A symbol check on the libraries, and tutorial scripts run in a sandbox without a network.
