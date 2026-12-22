"""A stand-in for GitHub's REST API on 127.0.0.1, for the tests of tester reports (R-APP-013, R-APP-014).

    fake_github.py --cert CERT --key KEY --scenario FILE --log FILE [--report-after SECONDS]

Prints "PORT <n>" once it listens. Until then it writes each stage of its start to stderr with the time since it
began, and if it is not listening after --report-after seconds (default 10) it writes where it is stuck (a Python
traceback of every thread), so that a start that fails on a computer nobody can look at says why. Reads the scenario file at every request, so a test can change the answers while the
server runs. A scenario is JSON:

    {"routes": [{"method": "GET", "path": "/repos/o/n/labels/tester-report", "status": 404,
                 "headers": {"x-ratelimit-reset": "1797174600"}, "body": {...}, "delay": 0}]}

A route with "gate": FILE answers only once that file exists, however long that takes, and then adds a line to
FILE.answered, also when the app had stopped waiting.

The first route whose method and path match answers; a route with "drop": true closes the connection without an
answer, as a GitHub out of reach; "*" matches any method or any path. Without a match the answer
is 404. Every request is added to the log file as one JSON line: method, path, headers and body. Of the Authorization header
only a SHA-256 is kept, so that no token is ever written by the tests.
"""

import faulthandler
import sys
import time

BEGAN = time.monotonic()


def stage(text):
    print(f"fake_github: {time.monotonic() - BEGAN:.2f} s {text}", file=sys.stderr, flush=True)


stage(f"python {sys.version.split()[0]} at {sys.executable}")

import argparse  # noqa: E402 - after the first stage, so that a slow import shows
import hashlib  # noqa: E402
import json  # noqa: E402
import os  # noqa: E402
import threading  # noqa: E402

lock = threading.Lock()


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--cert", required=True)
    parser.add_argument("--key", required=True)
    parser.add_argument("--scenario", required=True)
    parser.add_argument("--log", required=True)
    parser.add_argument("--report-after", type=float, default=10)
    parser.add_argument("--fail-for-test", help="end at once with this text and exit code 3 (tests of the message)")
    parser.add_argument("--hang-for-test", action="store_true", help="never listen (tests of the message)")
    options = parser.parse_args()
    faulthandler.dump_traceback_later(options.report_after)
    if options.fail_for_test:
        stage(options.fail_for_test)
        return 3

    import http.server
    import socket
    import socketserver
    import ssl
    stage("imported http.server and ssl " + ssl.OPENSSL_VERSION)
    if options.hang_for_test:
        while True:
            time.sleep(1)

    class Handler(http.server.BaseHTTPRequestHandler):
        protocol_version = "HTTP/1.1"

        def log_message(self, *args):  # nothing on the console
            pass

        def answer(self):
            length = int(self.headers.get("content-length") or 0)
            body = self.rfile.read(length).decode("utf-8", "replace") if length else ""
            auth = self.headers.get("authorization") or ""
            with lock, open(options.log, "a", encoding="utf-8") as log:
                headers = {name.lower(): value for name, value in self.headers.items() if name.lower() != "authorization"}
                log.write(json.dumps({"method": self.command, "path": self.path, "body": body, "headers": headers,
                                      "auth": hashlib.sha256(auth.encode()).hexdigest() if auth else ""}) + "\n")
            with open(options.scenario, encoding="utf-8") as file:
                routes = json.load(file).get("routes", [])
            route = next((r for r in routes if r.get("method", "*") in ("*", self.command)
                          and r.get("path", "*") in ("*", self.path)), {"status": 404, "body": {"message": "Not Found"}})
            if route.get("drop"):
                self.close_connection = True
                try:
                    self.request.shutdown(socket.SHUT_RDWR)
                except OSError:
                    pass
                return
            time.sleep(route.get("delay", 0))
            gate = route.get("gate")
            while gate and not os.path.exists(gate):
                time.sleep(0.02)
            content = json.dumps(route.get("body", {})).encode()
            try:
                self.send_response(route.get("status", 200))
                for name, value in route.get("headers", {}).items():
                    self.send_header(name, value)
                self.send_header("content-type", "application/json")
                self.send_header("content-length", str(len(content)))
                self.end_headers()
                self.wfile.write(content)
            except OSError:  # the app stopped waiting
                pass
            if gate:
                with lock, open(gate + ".answered", "a", encoding="utf-8") as answered:
                    answered.write("answered\n")

        do_GET = do_POST = do_PATCH = do_PUT = do_DELETE = answer

    class Server(http.server.ThreadingHTTPServer):
        daemon_threads = True

        def server_bind(self):
            # The inherited one calls socket.getfqdn, a reverse name lookup that can hang for over 30 s on GitHub's Mac (#151).
            socketserver.TCPServer.server_bind(self)
            self.server_name = "127.0.0.1"
            self.server_port = self.server_address[1]

        def handle_error(self, request, address):  # a client that did not trust us, or went away
            pass

    server = Server(("127.0.0.1", 0), Handler)
    stage(f"listening on 127.0.0.1:{server.server_address[1]}")
    context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    context.load_cert_chain(options.cert, options.key)
    server.socket = context.wrap_socket(server.socket, server_side=True, do_handshake_on_connect=False)
    stage("certificate loaded")
    print("PORT", server.server_address[1], flush=True)
    faulthandler.cancel_dump_traceback_later()
    server.serve_forever()


if __name__ == "__main__":
    sys.exit(main())
