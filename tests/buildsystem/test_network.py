"""Only the report sink and the update check can use the network (R-APP-020 TC-1); the connection watch of TC-2 reads an
strace log rightly (the watch itself runs in CI on Linux)."""
import os
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
sys.dont_write_bytecode = True

import network_check  # noqa: E402

BUILD = Path(os.environ["BUILD_DIR"])


class Symbols(unittest.TestCase):
    def test_no_other_module_uses_the_network(self):
        found = network_check.objects(BUILD)
        self.assertGreater(sum(len(files) for files in found.values()), 100, "the objects of the build are where CMake puts them")
        outside, inside = network_check.symbols(BUILD)
        self.assertEqual(["%s: %s" % (path.name, name) for path, name in outside], [])
        # The check finds what is there: both allowed modules use Qt Network.
        self.assertEqual({path.name.split(".")[0] for path, _ in inside}, {"github_sink", "update_check"})

    def test_names_of_each_system_are_found(self):
        self.assertEqual(network_check.network(["_connect", "_socket", "__ZN5QFile4openE"]), ["_connect", "_socket"])
        self.assertEqual(network_check.network(["__imp_WSAStartup", "getaddrinfo", "?get@QNetworkAccessManager@@QEAAPEAVQNetworkReply@@AEBVQNetworkRequest@@@Z"]),
                         ["?get@QNetworkAccessManager@@QEAAPEAVQNetworkReply@@AEBVQNetworkRequest@@@Z", "__imp_WSAStartup", "getaddrinfo"])
        self.assertEqual(network_check.network(["__ZN21QNetworkAccessManagerC1EP7QObject", "_OBJC_CLASS_$_NSURLSession"]),
                         ["_OBJC_CLASS_$_NSURLSession", "__ZN21QNetworkAccessManagerC1EP7QObject"])
        # QObject::connect is no socket.
        self.assertEqual(network_check.network(["__ZN7QObject7connectEPKS_PKcS1_S3_N2Qt14ConnectionTypeE"]), [])


class Watch(unittest.TestCase):
    def test_network_connections_are_counted_and_local_ones_not(self):
        trace = "\n".join([
            '4021  connect(3, {sa_family=AF_UNIX, sun_path="/tmp/.X11-unix/X99"}, 20) = 0',
            '4021  connect(7, {sa_family=AF_INET, sin_port=htons(443), sin_addr=inet_addr("140.82.112.6")}, 16) = -1 ENETUNREACH',
            '4022  connect(8, {sa_family=AF_INET6, sin6_port=htons(443), sin6_flowinfo=htonl(0), inet_pton(AF_INET6, "::1")}, 28) = 0',
            '4021  +++ exited with 0 +++'])
        self.assertEqual(len(network_check.connections(trace)), 2)
        self.assertEqual(network_check.connections(trace.splitlines()[0]), [])


if __name__ == "__main__":
    unittest.main()
