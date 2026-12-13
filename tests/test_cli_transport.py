"""Run python3 tests/test_cli_transport.py after building s9s.

Uses only loopback, isolated home directories, and an ephemeral OpenSSL cert.
"""

import json
import os
import ssl
import subprocess
import tempfile
import threading
import unittest
from http.server import BaseHTTPRequestHandler, HTTPServer
from pathlib import Path


CLI = Path(__file__).resolve().parents[1] / "s9s" / "s9s"
PASSWORD = "synthetic-login"
MARKER = "only-for-the-reader-042"
CONTENT = f"-----BEGIN PRIVATE KEY-----\n{MARKER}\n-----END PRIVATE KEY-----\n"


class Controller(BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass

    def do_POST(self):
        data = json.loads(self.rfile.read(int(self.headers["Content-Length"])))
        operation = data["operation"]
        self.server.seen.append((operation, self.connection.version()))
        reply = {"request_status": "Ok"}
        if operation == "authenticateWithPassword":
            if data.get("password") != PASSWORD:
                reply["request_status"] = "AccessDenied"
        elif operation == "cat":
            reply["file_content"] = CONTENT
        elif operation == "getClusterInfo":
            # Refuse any job after validating both authenticated connections.
            reply["cluster"] = {"cluster_id": 42, "cluster_type": "MYSQL"}
        else:
            reply["request_status"] = "InvalidRequest"
        body = json.dumps(reply).encode()
        self.send_response(200)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)


class TransportTest(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.user = self.root / "user.conf"
        self.system = self.root / "system.conf"
        self.log = self.root / "diagnostic.log"
        cert, key = self.root / "cert", self.root / "key"
        subprocess.run(
            ["openssl", "req", "-x509", "-newkey", "rsa:2048", "-nodes",
             "-subj", "/CN=localhost", "-days", "1", "-keyout", key, "-out", cert],
            check=True, capture_output=True,
        )
        context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
        context.load_cert_chain(cert, key)
        self.server = HTTPServer(("127.0.0.1", 0), Controller)
        self.addCleanup(self.server.server_close)
        self.server.seen = []
        self.server.socket = context.wrap_socket(self.server.socket, server_side=True)
        self.port = self.server.server_port
        worker = threading.Thread(target=self.server.serve_forever, daemon=True)
        worker.start()
        self.addCleanup(worker.join)
        self.addCleanup(self.server.shutdown)

    def cli(self, *args):
        result = subprocess.run(
            [CLI, *args, "--cmon-user=operator", "--password=" + PASSWORD,
             "--log-file=" + str(self.log), "--print-request"],
            env=dict(PATH=os.environ["PATH"], HOME=str(self.root),
                     S9S_USER_CONFIG=str(self.user), S9S_SYSTEM_CONFIG=str(self.system),
                     S9S_DEBUG_SAVE_REQUEST_EXAMPLES=str(self.root)),
            timeout=10, capture_output=True, text=True,
        )
        diagnostics = result.stderr + self.log.read_text()
        self.assertNotIn(PASSWORD, diagnostics + result.stdout)
        self.assertNotIn(MARKER, diagnostics)
        for path in self.root.glob("*.json"):
            body = path.read_text()
            self.assertNotIn(PASSWORD, body)
            self.assertNotIn(MARKER, body)
        return result

    def plan(self):
        self.server.seen.clear()
        result = self.cli("cluster", "--upgrade-cluster", "--cluster-id=42",
                          "--elastic-upgrade-mode=plan")
        self.assertEqual([op for op, _ in self.server.seen],
                         ["authenticateWithPassword", "getClusterInfo"])
        self.assertTrue(all(version for _, version in self.server.seen))
        self.assertEqual(result.returncode, 6)

    def test_mixed_case_https(self):
        self.user.write_text(
            f"[global]\ncontroller=HtTpS://127.0.0.1:{self.port}\n"
            f"controller_host_name=127.0.0.1\ncontroller_port={self.port}\n"
        )
        self.plan()

    def test_inherited_port_after_saving_url(self):
        self.system.write_text(f"[global]\ncontroller_port={self.port}\n")
        split = "[global]\ncontroller_host_name=127.0.0.1\n"
        self.user.write_text(split)
        self.plan()
        self.user.write_text(split + f"controller=https://127.0.0.1:{self.port}\n")
        self.plan()

    def test_cat_output_without_captured_content(self):
        self.user.write_text(f"[global]\ncontroller=https://127.0.0.1:{self.port}\n")
        args = ("tree", "--cat", "/home/operator/client.pem")
        plain = self.cli(*args)
        self.assertEqual(plain.returncode, 0)
        self.assertEqual(plain.stdout, CONTENT)
        diagnostic = self.cli(*args, "--verbose", "--print-json")
        self.assertEqual(diagnostic.returncode, 0)
        self.assertEqual(diagnostic.stdout.count(MARKER), 1)
        self.assertFalse(list(self.root.glob("*-cat-rep.json")))


if __name__ == "__main__":
    unittest.main()
