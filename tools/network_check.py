"""Which parts of HackCAD can open a network connection (R-APP-020 C1, TC-1 and TC-2).

    network_check.py symbols BUILD_DIR      lists the network functions that the objects of each HackCAD module use
    network_check.py watch LOG -- COMMAND   runs COMMAND under strace (Linux) and fails on any connection to a network

Only the report sink (github_sink) and the update check (update_check) may use the network; every other object of the
app's libraries and program must use none of the socket, name lookup and HTTP functions below. `symbols` exits with 1 and
names the object and the function otherwise. `watch` keeps the trace in LOG and exits with 1 when a connection to an
IPv4 or IPv6 address was attempted; local sockets (AF_UNIX), as a display server uses, are allowed.
"""
import os
import re
import subprocess
import sys
from pathlib import Path

# The modules of the app, as CMake names their object folders. Tests and tools are not part of the app.
MODULES = ("hackcad_kernel", "hackcad_core", "hackcad_scene", "hackcad_report", "hackcad_renderer", "hackcad_shell", "HackCAD")
# The two that may (R-APP-020 C1).
ALLOWED = ("github_sink", "update_check")
# Qt's network classes, in Itanium (13QNetworkReply) and MSVC (@QNetworkReply@) mangled names.
QT_CLASSES = re.compile(r"Q(?:NetworkAccessManager|NetworkReply|NetworkRequest|NetworkInformation|TcpSocket|TcpServer|UdpSocket|"
                        r"SslSocket|AbstractSocket|HostInfo|DnsLookup|HttpMultiPart|WebSocket|LocalServer)\b|"
                        r"\d+Q(?:NetworkAccessManager|NetworkReply|NetworkRequest|TcpSocket|UdpSocket|SslSocket|AbstractSocket|HostInfo)")
# Functions of the systems, as C names.
FUNCTIONS = {
    "socket", "connect", "sendto", "sendmsg", "getaddrinfo", "getnameinfo", "gethostbyname", "gethostbyname2", "gethostbyaddr",
    "WSAStartup", "WSASocketA", "WSASocketW", "WSAConnect", "WSAConnectByNameW", "WinHttpOpen", "WinHttpConnect",
    "InternetOpenA", "InternetOpenW", "InternetOpenUrlA", "InternetOpenUrlW", "URLDownloadToFileA", "URLDownloadToFileW",
    "CFSocketCreate", "CFStreamCreatePairWithSocketToHost", "CFHostCreateWithName", "nw_connection_create",
    "SCNetworkReachabilityCreateWithName", "OBJC_CLASS_$_NSURLSession", "OBJC_CLASS_$_NSURLConnection",
    "curl_easy_init", "curl_global_init",
}


def objects(build):
    """The object files of each module."""
    found = {}
    for module in MODULES:
        folder = Path(build) / "CMakeFiles" / ("%s.dir" % module)
        found[module] = sorted(p for p in folder.rglob("*") if p.suffix in (".o", ".obj") and p.is_file())
    return found


def undefined(path):
    """The names that an object uses from elsewhere."""
    if sys.platform == "win32":
        listing = subprocess.run(["dumpbin", "/SYMBOLS", str(path)], check=True, capture_output=True, text=True).stdout
        return {line.split("|", 1)[1].split()[0] for line in listing.splitlines() if " UNDEF " in line and "|" in line}
    nm = os.environ.get("NM") or "nm"
    listing = subprocess.run([nm, "-u", str(path)], check=True, capture_output=True, text=True).stdout
    return {line.split()[-1] for line in listing.splitlines() if line.strip() and not line.endswith(":")}


def plain(name):
    """A C name without what the system puts before it."""
    for prefix in ("__imp_", "_"):
        if name.startswith(prefix):
            name = name[len(prefix):]
    return name.split("@", 1)[0] if not name.startswith("?") else name


def network(names):
    """The names among these that reach the network."""
    return sorted(n for n in names if QT_CLASSES.search(n) or plain(n) in FUNCTIONS or plain(plain(n)) in FUNCTIONS)


def allowed(path):
    return any(path.name.startswith(name + ".") for name in ALLOWED)


def symbols(build):
    """(object, function) for each use outside the two modules; and the uses inside them, which show the check works."""
    outside, inside = [], []
    for files in objects(build).values():
        for path in files:
            for name in network(undefined(path)):
                (inside if allowed(path) else outside).append((path, name))
    return outside, inside


CONNECT = re.compile(r"\bconnect\((?:\d+), \{sa_family=(AF_INET6?)")


def connections(trace):
    """The connection attempts to a network address in an strace log."""
    return [line.strip() for line in trace.splitlines() if CONNECT.search(line)]


def watch(log, command):
    traced = subprocess.run(["strace", "-f", "-e", "trace=connect", "-o", log] + command, check=False)
    attempts = connections(Path(log).read_text(encoding="utf-8", errors="replace"))
    for attempt in attempts:
        print("connection attempted: %s" % attempt)
    print("%d connection attempts to a network" % len(attempts))
    return 1 if attempts or traced.returncode else 0


def main(arguments):
    if len(arguments) == 2 and arguments[0] == "symbols":
        outside, inside = symbols(arguments[1])
        for path, name in outside:
            print("%s uses %s" % (path, name))
        print("%d network uses outside %s; %d inside" % (len(outside), " and ".join(ALLOWED), len(inside)))
        return 1 if outside or not inside else 0
    if len(arguments) > 3 and arguments[0] == "watch" and arguments[2] == "--":
        return watch(arguments[1], arguments[3:])
    print(__doc__, file=sys.stderr)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
