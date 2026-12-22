---
title: Tester reports
---

# Tester reports

How a tester sends a problem report from Help › Report a problem to GitHub, and how the token that allows it is kept.
It realizes A-RPT-1 and implements R-APP-012, R-APP-013 and R-APP-014 (issue #11). The libraries it relies on, and
why, are in the repository's `docs/dependencies.md` (qtbase with Qt Network, OpenSSL on Linux, the credential stores).

## Who does what

```mermaid
flowchart TD
  menu["Help › Report a problem<br/><small>only while a token is stored</small>"] --> dialog["ReportDialog<br/><small>DLG-HELP-01, not modal</small>"]
  page["TesterReportsPage<br/><small>DLG-HELP-02, a page of Settings</small>"] --> reports
  dialog --> reports["TesterReports<br/><small>draft, token state, one send at a time</small>"]
  reports --> build["report::build<br/><small>pure, no Qt (P1)</small>"]
  reports --> sink["FeedbackSink<br/><small>send, cancel (P2)</small>"]
  sink --> github["GitHubSink<br/><small>Qt Network, HTTPS only (P3)</small>"]
  reports --> store["CredentialStore<br/><small>Keychain, Credential Manager, Secret Service</small>"]
  github --> store
```

- `src/report/report.cpp` builds the title, the text and the preview from what it is given, and nothing else. It is
  a library without Qt, tested like the core.
- `src/shell/feedback_sink.h` is the one way out (R-APP-013 C1). `GitHubSink` is the only implementation in the
  app; the tests add a recording one.
- `src/shell/credential_store.h` is the one way to the token. Each system has its own file; the tests use a fake.
- `src/shell/report_details.h` gives the five details for `report::build`; `reportDetails()` asks the version, the system and the graphics
  device, and nothing about the member, the computer or the project (R-APP-012 C1).
- `src/shell/github_sink.cpp` is `GitHubSink`; `credential_store_mac.cpp`, `credential_store_windows.cpp` and `credential_store_linux.cpp` are the
  stores of each system; `report_dialog.cpp` and `tester_reports_page.cpp` are the two windows.
- `src/shell/tester_reports.cpp` holds the draft and whether a token is stored, and tells the window when the menu
  item comes or goes.

## Decisions

**The report is what the preview shows, and nothing else.** `report::build` receives the title, the notes and five
details (version and build, system, graphics card and driver, workspace), and the preview is made from its output,
not separately: what is sent is byte for byte the previewed text. No path, project name, member name, computer
name, user name or token is among its inputs, so none can reach it; project content reaches it only if the member
types it into the notes. `@` before a letter or digit gets an invisible space after it, so a report cannot notify
anyone on GitHub. The member always sees the preview before anything is sent (A-RPT-1 K1).

**Nothing is sent without a click.** The only request a report makes starts from Send report in the open dialog
(A-UI-1 K3); there is no retry, no queue and no sending in the background or at close (R-APP-013 C5). The token
check of a new token starts from Save token. No other network code exists in the app (R-APP-020 C1).

**HTTPS only, with the system's checks.** The sink refuses an address that is not `https://` before any request,
leaves certificate checks on, follows no redirects and gives up after 15 seconds (R-APP-013 C4). It asks Qt Network
for the system's TLS (Secure Transport, Schannel, OpenSSL) and refuses to send with none, rather than falling back.
The token goes only in the `Authorization` header of requests to the configured GitHub address.

**The system's TLS is chosen first.** `main()` calls `GitHubSink::tlsBackend()` before anything else touches TLS:
Qt starts its default backend as soon as any TLS object exists (even when the backends are only listed), and after
that it cannot change. The wanted one is Secure Transport on macOS, Schannel on Windows and OpenSSL on Linux; Qt's
"cert-only" backend, which can read certificates but not connect, is never used. The test fixture does the same as
its first member, before it makes a certificate.

**The token lives in the credential store, and only there.** Saving puts it into the store and clears the field;
the field never shows it again, only "A token is saved on this computer". The app reads it from the store when a
report or a check is sent, keeps it in memory for that request only, and never writes it to a file, setting, log,
report, crash dump or test output (R-APP-014 C1, C2). Whether a token is stored is asked without reading it, so
macOS asks no permission at start. Without a store (on Linux, no libsecret or no running secret service, as on many
lab computers) nothing is stored, the page says so, and the menu item stays hidden; there is no fallback to a file.

**A new token is checked first.** Save token asks GitHub for the repository with the token. Refused (401, 403) or
not found (404): nothing is stored. GitHub out of reach: the page asks "Can't check the token now. Save it anyway?"
(R-APP-014 C4).

**The draft stays until it is sent.** Title and notes live in `TesterReports` for the life of the app, so a failed
send, Cancel or closing the dialog keeps them (R-APP-014 C6); they are never written to disk.

**Tests never reach GitHub or the real store.** The sink is tested against `tests/shell/fake_github.py`, a small
HTTPS server on 127.0.0.1 that answers from a scenario file and logs the requests it gets, with the Authorization
header replaced by its hash. Its certificate is made for each run with `openssl` and trusted only by the sink under
test. A route marked `drop` closes the connection without an answer, which is how the tests show a GitHub out of
reach without stopping the server. A route marked `gate` takes the request and answers only when the test opens the
gate, so no test has to guess how long a busy computer needs. The credential store is a fake in memory. The test of R-APP-014 TC-1 points the data, settings and temporary
folders at a test folder and looks through every file there, and through every log message, for the token.

## Who issues tokens

The documents do not say who gives testers their tokens, nor with which rights. A fine-grained token with "Issues:
read and write" on the one repository is enough to send; GitHub only keeps the label when the tester may triage the
repository, so without it a report arrives without `tester-report`. That decision is the developer's.

## Tests

| Test | What it shows |
|---|---|
| `report_tests` | R-APP-012: the text, `unknown` details, the title rules, no `@` mention, no path or name (no Qt) |
| `github_sink_test` | R-APP-013 against the fake server: one issue with the label, the label made when missing and the issue still sent when it cannot be, another repository, 401, 403, 404 and 503, waiting until the time GitHub names (429, 403 with a reset, `Retry-After`), a silent server, a closed port, an untrusted certificate, plain HTTP refused before any request, Cancel, the token check; and the fake server's own message when it ends at once or never listens |
| `tester_reports_test` | R-APP-014: the token written nowhere (files, temporary folder, log messages, the server's log), no store, the menu following the token, the text kept after a failure, the window turning while a send waits, and that this is noticed when it does not |
| `screens_test` | DLG-HELP-01 and DLG-HELP-02 against their clauses, in light and dark |

The silent-server test waits one second instead of fifteen: it checks that the default is 15 000 ms and sets a
shorter one for the run.

**Sending does not hold the window** (`sendingDoesNotHoldTheWindow`, R-APP-013 TC-4, issue #161). The server answers only
after the checks, so sending that waits for the answer can never pass, however fast or slow the computer is. The click,
the longest time without a turn of the view and Cancel may take 0.5 s each, the best of up to 5 rounds.
`sendingThatHoldsTheWindowIsNoticed` runs the same checks with `BlockingSink` (`tests/shell/fake_reports.h`), which holds
the window until the answer, in the click or after the click; each has to be found.

**The fake server, started once and never skipped silently** (`tests/shell/fake_github.h`, issue #151). Each test
class starts one server, in the first test that needs it, and every test then empties its scenario and its request
log. It waits up to 30 s for the line `PORT n`, and logs `fake GitHub server ready in … ms` with the Python and
`openssl` it used; the CI page of each system lists that line. A test skips only when no `openssl` program was found
when the build was configured. Where the tools are, a server that does not start, or a Qt without TLS, fails the
test, with a message that names:

- the time waited for the server and for its certificate, and the whole command;
- the fake servers still running (`ps`, not on Windows), with their state, age and processor use;
- the state the server was in when given up, its exit code, and everything it wrote: `fake_github.py` writes each
  stage of its start (Python version and path, imports, listening, certificate) to stderr, and after 10 s without
  listening a Python traceback of where it is stuck;
- whether Python alone starts, has `ssl` and may listen on 127.0.0.1.

`github_sink_test` proves that message with a server that ends at once and one that never listens.

**GitHub's Mac (issue #151), cause found.** In run 49441067306 the first server of `github_sink_test` started and its
test passed; every later start there gave no `PORT` line within 10 s and wrote nothing. The message of run 49461122863
named the cause: `http.server.HTTPServer.server_bind` calls `socket.getfqdn`, a reverse name lookup that does not answer
on that computer (over 30 s) and only sometimes. The server's own `server_bind` now calls `socketserver.TCPServer.server_bind`
and sets `server_name` to `127.0.0.1` itself, so nothing is looked up; run with `socket.getfqdn` made to hang, it
prints its `PORT` line in 0.2 s (the old one never did). Starting one server per test class stays, and a failed start
still fails the test with the message above. Not shown yet: a green run of the mac-arm64 job.

## The update check, and nothing else on the network (R-APP-020)

Only two parts of HackCAD may open a connection: the report sink above and the update check (`src/shell/update_check.h`, `.cpp`).
The check is off until the member turns on "Check for updates" on page "Network" of the settings (DLG-SHELL-03.E6). Then, at the start,
`UpdateCheck` sends one GET to GitHub's `repos/hackpgh/HackCAD-prototype/releases/latest`, with the headers `User-Agent:
HackCAD/<version> (<system>)`, `Accept` and `Accept-Language`, and nothing else: no cookie, no identifier, no cache headers. A newer
version is shown on the same page as "HackCAD ‹version› is out" with "Open the release page" (S5), which opens the page in the system's
browser through `QDesktopServices` only when it is clicked, and only an `https` address. No usage data is collected anywhere.

| Test | What it shows |
|---|---|
| `shell.update_check_test` | page Network; off, nothing is sent; on, one request with the version and the system only; an older or no answer shows nothing; the release page opens once, after the click (R-APP-020 TC-3) |
| `build.network` (`tools/network_check.py symbols`) | no module but `github_sink` and `update_check` imports a socket, DNS or HTTP function (TC-1, with `nm`) |
| ci.yml, step "The acceptance steps open no connection (Linux)" | the acceptance scripts under `strace`, with every `connect` that is not local counted: zero (TC-2, Linux on GitHub only) |

A double-clicked `.hackcad` file reaches the app as an event on macOS and as the argument elsewhere (`src/shell/file_open.h`, `.cpp`,
`shell.file_open_test`; R-APP-018 C4).

## Known limits

- **Only macOS was run here.** The Windows store (Credential Manager) and the Linux store (libsecret through
  `dlopen`) are built and tested by CI only; whether Schannel trusts the test's own certificate is first seen there.
- **The build number** is the CI run number (`GITHUB_RUN_NUMBER`); a local build says `unknown`.
- **The graphics driver** is what Dawn reports for the adapter; where it reports nothing the line says `unknown`.
- **The update check** asks only at the start; a version found while the app runs is shown at the next start.

