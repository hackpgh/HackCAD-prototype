"""A stand-in for GitHub's REST API on 127.0.0.1, for the tests of tester reports (R-APP-013, R-APP-014).

    fake_github.py --cert CERT --key KEY --scenario FILE --log FILE

Prints "PORT <n>" once it listens. Reads the scenario file at every request, so a test can change the answers while the
server runs. A scenario is JSON:

    {"routes": [{"method": "GET", "path": "/repos/o/n/labels/tester-report", "status": 404,
                 "headers": {"x-ratelimit-reset": "1797174600"}, "body": {...}, "delay": 0}]}

The first route whose method and path match answers; "*" matches any method or any path. Without a match the answer
is 404. Every request is added to the log file as one JSON line: method, path and body. Of the Authorization header
only a SHA-256 is kept, so that no token is ever written by the tests.
"""

import argparse
import hashlib
import http.server
import json
import ssl
import sys
import threading
import time

lock = threading.Lock()


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--cert", required=True)
    parser.add_argument("--key", required=True)
    parser.add_argument("--scenario", required=True)
    parser.add_argument("--log", required=True)
    options = parser.parse_args()

    class Handler(http.server.BaseHTTPRequestHandler):
        protocol_version = "HTTP/1.1"

        def log_message(self, *args):  # nothing on the console
            pass

        def answer(self):
            length = int(self.headers.get("content-length") or 0)
            body = self.rfile.read(length).decode("utf-8", "replace") if length else ""
            auth = self.headers.get("authorization") or ""
            with lock, open(options.log, "a", encoding="utf-8") as log:
                log.write(json.dumps({"method": self.command, "path": self.path, "body": body,
                                      "auth": hashlib.sha256(auth.encode()).hexdigest() if auth else ""}) + "\n")
            with open(options.scenario, encoding="utf-8") as file:
                routes = json.load(file).get("routes", [])
            route = next((r for r in routes if r.get("method", "*") in ("*", self.command)
                          and r.get("path", "*") in ("*", self.path)), {"status": 404, "body": {"message": "Not Found"}})
            time.sleep(route.get("delay", 0))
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

        do_GET = do_POST = do_PATCH = do_PUT = do_DELETE = answer

    class Server(http.server.ThreadingHTTPServer):
        daemon_threads = True

        def handle_error(self, request, address):  # a client that did not trust us, or went away
            pass

    server = Server(("127.0.0.1", 0), Handler)
    context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    context.load_cert_chain(options.cert, options.key)
    server.socket = context.wrap_socket(server.socket, server_side=True, do_handshake_on_connect=False)
    print("PORT", server.server_address[1], flush=True)
    server.serve_forever()


if __name__ == "__main__":
    sys.exit(main())
