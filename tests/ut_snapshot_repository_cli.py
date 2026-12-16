#!/usr/bin/env python3
"""Offline tests of s9s backup --create-snapshot-repository against a fake
controller on loopback: what is sent, what is printed and the exit code."""
import json
import os
import subprocess
import tempfile
import threading
import unittest
from http.server import BaseHTTPRequestHandler, HTTPServer
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BINARY = ROOT / "s9s" / "s9s"
CREATE = ["--create-snapshot-repository", "--cluster-id=1", "--snapshot-repository=r1",
          "--snapshot-repo-type=s3", "--credential-id=2", "--s3-bucket=b",
          "--s3-region=eu-west-1"]
MESSAGE = "Nodes os1, os2 lack the repository-s3 plugin."
REFUSAL = dict(request_status="InvalidRequest", error_string=MESSAGE,
               nodes_lacking_plugin=["os1", "os2"],
               required_job_command="create_snapshot_repository")
HINT = ("Run the command again with --restart-nodes=os1,os2 to install the plugin on these "
        "nodes and restart them one at a time.")
NO_LIST = ("The --restart-nodes option needs the nodes to restart, e.g. "
           "--restart-nodes=host1,host2. Run the command without it to see the nodes that "
           "lack the repository-s3 plugin.")


class Rpc(BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass

    def do_POST(self):
        body = json.loads(self.rfile.read(int(self.headers["Content-Length"])))
        if self.path.startswith("/v2/auth"):
            data = dict(request_status="Ok", user=dict(user_name="admin", user_id=3))
        else:
            self.server.calls.append((self.path, body))
            data = self.server.answers.pop(0) if self.server.answers else dict(
                request_status="InvalidRequest", error_string="unexpected request")
        raw = json.dumps(dict(data, request_id=body.get("request_id"))).encode()
        self.send_response(200)
        self.send_header("Content-Length", str(len(raw)))
        self.end_headers()
        self.wfile.write(raw)


class SnapshotRepository(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        work = tempfile.TemporaryDirectory()
        cls.addClassCleanup(work.cleanup)
        cls.home = work.name
        server = cls.server = HTTPServer(("127.0.0.1", 0), Rpc)
        threading.Thread(target=server.serve_forever, daemon=True).start()
        cls.addClassCleanup(server.server_close)
        cls.addClassCleanup(server.shutdown)

    def s9s(self, args, answers=(), code=0):
        self.server.calls, self.server.answers = [], list(answers)
        library = str(ROOT / "libs9s") + os.pathsep + os.environ.get("LD_LIBRARY_PATH", "")
        env = dict(os.environ, HOME=self.home, LD_LIBRARY_PATH=library)
        argv = [BINARY, "backup", f"--controller=http://127.0.0.1:{self.server.server_port}",
                "--cmon-user=admin", "--password=fixture", *args]
        proc = subprocess.run(argv, capture_output=True, text=True, timeout=20, env=env)
        self.assertEqual(proc.returncode, code, (proc.stdout, proc.stderr))
        self.assertFalse(self.server.answers, "a canned reply was not asked for")
        return proc.stdout, proc.stderr, [body for _, body in self.server.calls]

    def test_provider_refused_nothing_sent(self):
        for extra in ([], ["--cloud-provider=gcs"], ["--cloud-provider=gcs", "--restart-nodes=os1"]):
            with self.subTest(extra=extra):
                out, err, calls = self.s9s(CREATE + extra, code=6)
                self.assertEqual(calls, [])
                self.assertNotIn("Created.", out)
                self.assertIn("--cloud-provider=aws or --cloud-provider=s3", err)

    def test_created(self):
        out, err, calls = self.s9s(CREATE + ["--cloud-provider=s3"], [dict(request_status="Ok")])
        self.assertEqual(out, "Created.\n")
        self.assertEqual([c["operation"] for c in calls], ["snapshotRepository"])

    def test_refusal_names_the_option(self):
        out, err, _ = self.s9s(CREATE + ["--cloud-provider=s3"], [REFUSAL], code=2)
        self.assertEqual(out, "")
        self.assertEqual(err.splitlines(), [MESSAGE, HINT])
        out, err, _ = self.s9s(CREATE + ["--cloud-provider=s3", "--print-json"], [REFUSAL], code=2)
        self.assertEqual(json.loads(out)["nodes_lacking_plugin"], ["os1", "os2"])
        self.assertNotIn("--restart-nodes", err)

    def test_failure(self):
        out, err, _ = self.s9s(CREATE + ["--cloud-provider=s3"],
                               [dict(request_status="AccessDenied", error_string="Access denied.")],
                               code=3)
        self.assertEqual(out, "")
        self.assertEqual(err.splitlines(), ["Access denied."])

    def test_job(self):
        out, err, calls = self.s9s(CREATE + ["--cloud-provider=s3", "--restart-nodes=os1,os2"],
                                   [dict(request_status="Ok", job=dict(job_id=42))])
        self.assertEqual(out, "Job with ID 42 registered.\n")
        self.assertEqual([c["operation"] for c in calls], ["createJobInstance"])
        spec = calls[0]["job"]["job_spec"]
        self.assertEqual(spec["command"], "create_snapshot_repository")
        self.assertEqual(spec["job_data"]["nodes_to_restart"], ["os1", "os2"])
        self.assertNotIn("allow_downtime", spec["job_data"])
        out, err, calls = self.s9s(
            CREATE + ["--cloud-provider=s3", "--restart-nodes=os1", "--allow-downtime"],
            [dict(REFUSAL, error_string="Job refused.")], code=2)
        self.assertIs(calls[0]["job"]["job_spec"]["job_data"]["allow_downtime"], True)
        self.assertIn("Job refused.", err)

    def test_job_wait(self):
        args = CREATE + ["--cloud-provider=s3", "--restart-nodes=os1", "--wait"]
        for status, code in (("FINISHED", 0), ("FAILED", 1)):
            with self.subTest(status=status):
                job = dict(job_id=42, status=status, job_spec={}, title="t", progress_percent=100)
                # The wait reads the job once for its state and once more when it ended.
                out, err, calls = self.s9s(args, [dict(request_status="Ok", job=dict(job_id=42))]
                                           + [dict(request_status="Ok", job=job)] * 2, code=code)
                self.assertEqual([c["operation"] for c in calls],
                                 ["createJobInstance", "getJobInstance", "getJobInstance"])
                self.assertEqual({c["job_id"] for c in calls[1:]}, {42})

    def test_restart_nodes_needs_the_list(self):
        for value in (["--restart-nodes"], ["--restart-nodes="]):
            with self.subTest(value=value):
                out, err, calls = self.s9s(CREATE + ["--cloud-provider=s3", *value], code=6)
                self.assertEqual(calls, [])
                self.assertIn(NO_LIST, err)

    def test_refused_by_the_client_is_bad_options(self):
        for args in ([a for a in CREATE if a != "--cluster-id=1"] + ["--cloud-provider=s3"],
                     ["--delete-snapshot-repository", "--snapshot-repository=r1"]):
            with self.subTest(args=args):
                out, err, calls = self.s9s(args, code=6)
                self.assertEqual(calls, [])
                self.assertEqual(out, "")


if __name__ == "__main__":
    unittest.main()
