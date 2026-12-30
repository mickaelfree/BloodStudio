# SPDX-License-Identifier: GPL-3.0-only
"""Exercise the actual OAuth loopback server without a browser or external API."""
import select
import shlex
import shutil
import socket
import subprocess
import tempfile
import unittest
from pathlib import Path

MOCK = Path(__file__).with_name("account_callback_mock.c")
MODULE = MOCK.parent.parent / "studio/native/account_callback.c"
PACKAGE = "libsoup-3.0 >= 3.2"
PORT = 53682
HOST = f"localhost:{PORT}"
CALLBACK = "/oauth/callback?"
VALID = CALLBACK + "state=mock-state&code=mock%2Bcode_1-2"


@unittest.skipUnless(shutil.which("cc") and shutil.which("pkg-config"), "requires native tools")
class CallbackTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if subprocess.run(["pkg-config", "--exists", PACKAGE]).returncode:
            raise unittest.SkipTest("optional desktop sign-in dependencies unavailable")
        flags = subprocess.check_output(["pkg-config", "--cflags", "--libs", PACKAGE], text=True)
        work = tempfile.TemporaryDirectory()
        cls.addClassCleanup(work.cleanup)
        cls.binary = Path(work.name) / "account_callback_mock"
        subprocess.run(["cc", "-Wall", "-Wextra", "-Werror", "-std=c17", str(MOCK), str(MODULE),
                        *shlex.split(flags), "-o", cls.binary], check=True)

    def setUp(self):
        self.proc = subprocess.Popen([self.binary], stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        self.addCleanup(self.cleanup_process)
        self.assertTrue(select.select([self.proc.stdout], [], [], 4)[0])
        if self.proc.stdout.readline() != b"READY\n":
            self.fail(self.proc.communicate(timeout=2)[1])

    def cleanup_process(self):
        if self.proc.poll() is None:
            self.proc.kill()
        self.proc.communicate(timeout=2)

    def check_result(self, expected, duplicate_host=False):
        out, err = self.proc.communicate(timeout=4)
        self.assertEqual(self.proc.returncode, 0, err)
        # libsoup 3.8 reports duplicate Host before our handler sees the request.
        if duplicate_host and err:
            self.assertRegex(err, rb"^\s*\(process:\d+\): libsoup-WARNING \*\*: [\d:.]+: "
                                 rb"soup_message_headers_append_common: Rejecting duplicate Host header\s*$")
        else:
            self.assertEqual(err, b"")
        self.assertEqual(out, expected + b"\n")

    def request(self, target, *, host=HOST, method="GET", ip="127.0.0.1", ok=False):
        with socket.create_connection((ip, PORT), timeout=3) as client:
            client.sendall(f"{method} {target} HTTP/1.1\r\nHost: {host}\r\nConnection: close\r\n\r\n".encode())
            with client.makefile("rb") as stream:
                reply = stream.read()
        self.assertEqual(reply.split(b" ")[1:2], [b"200" if ok else b"400"], reply)
        for secret in (b"mock-state", b"mock+code", b"mock%", b"untrusted"):
            self.assertNotIn(secret, reply)
        if ok:
            self.assertIn(b"cache-control: no-store", reply.lower())
            self.assertIn(b"referrer-policy: no-referrer", reply.lower())
            self.assertIn(b"default-src 'none'", reply)
            self.assertIn(b"close this tab", reply)

    def test_bad_requests_do_not_consume_login(self):
        for query in ("", "code=abc", "state=mock-state", "state=other&code=abc",
                      "state=cancelled&code=abc", "state=other&error=access_denied",
                      "state=mock-state&code=", "state=mock-state&code=abc%00d",
                      "state=mock-state&code=a%0Ab", "state=mock-state&code=a+b",
                      "state=mock-state&code=a%zz", "state=mock-state&code=a&",
                      "state=mock-state&error=%3Cunsafe%3E", "state=mock-state&error=",
                      "state=mock-state&code=" + "a" * 4097,
                      "state=mock-state&code=a&code=b", "state=mock-state&%63ode=a&code=b",
                      "state=mock-state&state=mock-state&code=a",
                      "state=mock-state&error=a&error=b", "state=mock-state&code=a&error=b",
                      "state=mock-state&code=a&redirect_uri=untrusted"):
            self.request(CALLBACK + query)
        self.request(VALID, method="POST")
        self.request(VALID, host="untrusted")
        self.request(VALID, host="localhost:1")
        self.request(VALID, host=HOST + "\r\nHost: untrusted")
        self.request("/wrong" + VALID)
        self.request("http://untrusted" + VALID)
        self.request(VALID, ok=True)
        self.check_result(b"OK", duplicate_host=True)

    def test_incomplete_request_does_not_block_real_reply(self):
        with socket.create_connection(("127.0.0.1", PORT), timeout=3) as incomplete:
            incomplete.sendall(b"GET / HTTP/1.1\r\n")
            self.request(VALID, ok=True)
            self.check_result(b"OK")

    def test_denial(self):
        self.request(CALLBACK + "error=access_denied&error_description=untrusted&state=mock-state", ok=True)
        self.check_result(b"DENIED")

    def test_other_errors_never_echo_provider_text(self):
        self.request(CALLBACK + "state=mock-state&error=untrusted", ok=True)
        self.check_result(b"FAILED")

    def test_ipv6(self):
        if not socket.has_ipv6:
            self.skipTest("IPv6 unavailable")
        try:
            with socket.socket(socket.AF_INET6, socket.SOCK_STREAM) as probe:
                probe.bind(("::1", 0))
        except OSError:
            self.skipTest("IPv6 loopback unavailable")
        self.request(VALID, ip="::1", ok=True)
        self.check_result(b"OK")


if __name__ == "__main__":
    unittest.main()
