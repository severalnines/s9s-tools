#!/usr/bin/env python3
"""Offline tests of s9s backup --create-snapshot-repository and
--delete-snapshot-repository against a fake controller on loopback: every
request sent (the login included), what is printed and the exit code."""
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
DELETE = ["--delete-snapshot-repository", "--cluster-id=1", "--snapshot-repository=r1"]
LOGIN = "authenticateWithPassword"
# The controller's refusal when nodes have not loaded repository-s3, as
# CmonRpcV2Backup::setSnapshotRepositoryCreationRefusal() fills it: the text
# is both the error_string and the one entry of messages.
MESSAGE = ("The repository-s3 plugin is not loaded on os1, os2. Loading it needs a restart of "
           "these nodes, so the repository was not created. Create it with the "
           "create_snapshot_repository job, with nodes_to_restart set to these nodes: the job "
           "installs the plugin, restarts the nodes one at a time and creates the repository.")
REFUSAL = dict(request_status="InvalidRequest", error_string=MESSAGE, messages=[MESSAGE],
               nodes_lacking_plugin=["os1", "os2"],
               required_job_command="create_snapshot_repository")
HINT = ("Run the command again with --restart-nodes=os1,os2 to install the plugin on these "
        "nodes and restart them one at a time.")
NO_LIST = ("The --restart-nodes option needs the nodes to restart, e.g. "
           "--restart-nodes=host1,host2. Run the command without it to see the nodes that "
           "lack the repository-s3 plugin.")
PROVIDER = "The --cloud-provider=aws or --cloud-provider=s3 option must be specified."
NAME = "The snapshot repository name must be specified. Use: --snapshot-repository"
TYPE = "The snapshot repository type must be specified."
ONLY_S3 = "Only the s3 snapshot repository type is supported. Use: --snapshot-repo-type=s3"
CREDENTIAL = "The cloud credentials ID of the cluster must be specified."
NOT_A_NUMBER = "The --credential-id is invalid; use a whole number above 0."
NO_CLUSTER = "The cluster ID or the cluster name must be specified."
CLUSTER_NOT_A_NUMBER = "The --cluster-id is invalid; use a whole number above 0."
NAME_NEEDS_JOB = "A cluster name needs --restart-nodes. Use: --cluster-id"
DELETE_NO_ID = "The cluster id must be specified. Use: --cluster-id"
BUCKET = "The s3 bucket name to use must be specified."
REGION = "The s3 region to use must be specified."
# What follows the colon is the operating system's last error text, which an
# orderly close does not determine, so only the part before it is compared.
NO_DATA = "No data received from controller (1, 127.0.0.1:{port} TLS: no): "
# An answer that closes the connection without a reply.
DISCONNECT = "disconnect"


def without(args, prefix):
    return [a for a in args if not a.startswith(prefix)]


class Rpc(BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass

    def do_POST(self):
        body = json.loads(self.rfile.read(int(self.headers["Content-Length"])))
        self.server.calls.append((self.path, body))
        if self.path.startswith("/v2/auth"):
            data = dict(request_status="Ok", user=dict(user_name="admin", user_id=3))
        else:
            data = self.server.answers.pop(0) if self.server.answers else dict(
                request_status="InvalidRequest", error_string="unexpected request")
        if data == DISCONNECT:
            self.close_connection = True
            return
        raw = data if isinstance(data, bytes) else json.dumps(
            dict(data, request_id=body.get("request_id"))).encode()
        self.send_response(200)
        self.send_header("Content-Length", str(len(raw)))
        self.end_headers()
        self.wfile.write(raw)


class Loopback(unittest.TestCase):
    maxDiff = None

    @classmethod
    def setUpClass(cls):
        work = tempfile.TemporaryDirectory()
        cls.addClassCleanup(work.cleanup)
        cls.home = work.name
        server = cls.server = HTTPServer(("127.0.0.1", 0), Rpc)
        threading.Thread(target=server.serve_forever, daemon=True).start()
        cls.addClassCleanup(server.server_close)
        cls.addClassCleanup(server.shutdown)

    def s9s(self, args, answers=(), code=0, environment=(), mode='backup'):
        """Returns stdout, stderr and the body of every request, the login included."""
        self.server.calls, self.server.answers = [], list(answers)
        library = str(ROOT / "libs9s") + os.pathsep + os.environ.get("LD_LIBRARY_PATH", "")
        # No configuration, debug or request-dump setting of the machine applies,
        # nor what S9sOptions reads from the environment even with
        # S9S_IGNORE_CONFIG (CMON_CONTROLLER, CMON_CLUSTER_ID, COLUMNS).
        env = {key: value for key, value in os.environ.items()
               if not key.startswith(("S9S_", "CMON_")) and key != "COLUMNS"}
        env.update(HOME=self.home, LD_LIBRARY_PATH=library, S9S_IGNORE_CONFIG="1")
        env.update(environment)
        # A None value removes the variable.
        env = {key: value for key, value in env.items() if value is not None}
        argv = [BINARY, mode, f"--controller=http://127.0.0.1:{self.server.server_port}",
                "--cmon-user=admin", "--password=fixture", *args]
        proc = subprocess.run(argv, capture_output=True, text=True, timeout=20, env=env)
        self.assertEqual(proc.returncode, code, (proc.stdout, proc.stderr))
        self.assertFalse(self.server.answers, "a canned reply was not asked for")
        return proc.stdout, proc.stderr, [body for _, body in self.server.calls]

    def operations(self, calls):
        return [call["operation"] for call in calls]

    def configured(self, cluster_id):
        """The environment that has s9s read an s9s.conf whose default_cluster_id
        is the one given, and no system configuration."""
        path = Path(self.home) / "default-cluster.conf"
        path.write_text(f"[global]\ndefault_cluster_id = {cluster_id}\n")
        return {"S9S_IGNORE_CONFIG": None, "S9S_USER_CONFIG": str(path),
                "S9S_SYSTEM_CONFIG": str(Path(self.home) / "no-system.conf")}


class SnapshotRepository(Loopback):
    def assertRefusedBeforeLogin(self, args, message, environment=()):
        """Refused by the client: exit 6, the reason once on stderr, nothing on
        stdout (no earlier reply printed as the result) and no request at all."""
        for extra in ([], ["--print-json"]):
            with self.subTest(args=args, extra=extra, environment=environment):
                out, err, calls = self.s9s(args + extra, code=6, environment=environment)
                self.assertEqual(calls, [])
                self.assertEqual(out, "")
                self.assertEqual(err, message + "\n")

    def test_provider_refused_before_login(self):
        for extra in ([], ["--cloud-provider=gcs"], ["--cloud-provider=gcs", "--restart-nodes=os1"]):
            self.assertRefusedBeforeLogin(CREATE + extra, PROVIDER)

    def test_invalid_options_refused_before_login(self):
        cases = [(without(CREATE, "--snapshot-repository="), NAME),
                 (CREATE + ["--snapshot-repository="], NAME),
                 (without(CREATE, "--snapshot-repo-type="), TYPE),
                 (CREATE + ["--snapshot-repo-type=fs"], ONLY_S3),
                 (CREATE + ["--snapshot-repo-type="], ONLY_S3),
                 (without(CREATE, "--credential-id="), CREDENTIAL),
                 (CREATE + ["--credential-id="], NOT_A_NUMBER),
                 (without(CREATE, "--s3-bucket="), BUCKET),
                 (CREATE + ["--s3-bucket="], BUCKET),
                 (without(CREATE, "--s3-region="), REGION),
                 (CREATE + ["--s3-region="], REGION)]
        for args, message in cases:
            for form in ([], ["--restart-nodes=os1"]):
                self.assertRefusedBeforeLogin(args + ["--cloud-provider=s3"] + form, message)

    def test_credential_id_must_be_a_decimal_number(self):
        """The id is sent as the controller's integer: anything that is not a
        whole decimal number above zero, written without a leading zero (the
        option is read with C's base detection, so 010 would be sent as 8), is
        refused as invalid, in both forms; only a missing option gets the
        missing-id message."""
        for value in ("", "12abc", "2junk", "1.5", " 2", "2 ", "+2", "010", "0x10", "0", "-2",
                      "abc", "99999999999"):
            for form in ([], ["--restart-nodes=os1"]):
                self.assertRefusedBeforeLogin(
                    CREATE + ["--cloud-provider=s3", f"--credential-id={value}"] + form,
                    NOT_A_NUMBER)

    def test_credential_id_sent_as_given(self):
        args = CREATE + ["--cloud-provider=s3", "--credential-id=12"]
        _, _, calls = self.s9s(args, [dict(request_status="Ok")])
        self.assertEqual(calls[1]["repository"]["job"]["job_data"]["credential_id"], 12)
        _, _, calls = self.s9s(args + ["--restart-nodes=os1"],
                               [dict(request_status="Ok", job=dict(job_id=42))])
        self.assertEqual(calls[1]["job"]["job_spec"]["job_data"]["credential_id"], 12)

    def test_job_form_needs_a_cluster(self):
        """The job form is refused without a cluster id or a non-empty cluster
        name (a --cluster-id given is refused as invalid, below)."""
        job = without(CREATE, "--cluster-id=") + ["--cloud-provider=s3", "--restart-nodes=os1"]
        for cluster in ([], ["--cluster-name="]):
            self.assertRefusedBeforeLogin(job + cluster, NO_CLUSTER)

    def test_job_form_cluster_id_must_be_a_decimal_number(self):
        """The job form refuses a --cluster-id that is not a whole decimal
        number above zero, empty included, with or without a cluster name; the
        synchronous form keeps the earlier parsing (12abc is sent as 12)."""
        job = without(CREATE, "--cluster-id=") + ["--cloud-provider=s3", "--restart-nodes=os1"]
        for value in ("", "12abc", "1.5", " 2", "+2", "010", "abc", "0", "-1", "0x10"):
            self.assertRefusedBeforeLogin(job + [f"--cluster-id={value}"], CLUSTER_NOT_A_NUMBER)
        for value in ("", "abc", "0", "-1", "0x10", "12abc"):
            self.assertRefusedBeforeLogin(job + [f"--cluster-id={value}", "--cluster-name=es1"],
                                          CLUSTER_NOT_A_NUMBER)
        _, _, calls = self.s9s(job + ["--cluster-id=12"],
                               [dict(request_status="Ok", job=dict(job_id=42))])
        self.assertEqual(calls[1]["cluster_id"], 12)
        _, _, calls = self.s9s(without(CREATE, "--cluster-id=")
                               + ["--cloud-provider=s3", "--cluster-id=12abc"],
                               [dict(request_status="Ok")])
        self.assertEqual(calls[1]["cluster_id"], 12)

    def test_job_named_by_cluster_name_sends_only_the_name(self):
        """The controller takes a cluster_id over a cluster_name, so a job
        named by --cluster-name alone does not carry the id CMON_CLUSTER_ID
        sets; an id given on the command line is still sent."""
        job = without(CREATE, "--cluster-id=") + ["--cloud-provider=s3", "--restart-nodes=os1",
                                                  "--cluster-name=es1"]
        answer = [dict(request_status="Ok", job=dict(job_id=42))]
        _, _, calls = self.s9s(job, answer, environment={"CMON_CLUSTER_ID": "7"})
        self.assertEqual(calls[1]["cluster_name"], "es1")
        self.assertNotIn("cluster_id", calls[1])
        self.assertNotIn("cluster_id", calls[1]["job"])
        _, _, calls = self.s9s(job + ["--cluster-id=3"], answer,
                               environment={"CMON_CLUSTER_ID": "7"})
        self.assertEqual(calls[1]["cluster_id"], 3)
        # Without a name the environment's id names the cluster, as before.
        _, _, calls = self.s9s(without(job, "--cluster-name="), answer,
                               environment={"CMON_CLUSTER_ID": "7"})
        self.assertEqual(calls[1]["cluster_id"], 7)

    def test_synchronous_create_needs_the_cluster_id(self):
        """The synchronous request names its cluster by cluster_id alone (the
        controller does not read cluster_name there), so a --cluster-name
        without a --cluster-id is refused before the login, also when
        CMON_CLUSTER_ID or s9s.conf gives a default id, which would otherwise
        pick the cluster. With --cluster-id the request is the one sent
        without the name, plus the name (the creation time aside)."""
        create = without(CREATE, "--cluster-id=") + ["--cloud-provider=s3", "--cluster-name=es1"]
        for environment in ({}, {"CMON_CLUSTER_ID": "7"}, self.configured(7)):
            self.assertRefusedBeforeLogin(create, NAME_NEEDS_JOB, environment)
        self.assertRefusedBeforeLogin(create + ["--cluster-id="], NAME_NEEDS_JOB)
        # The configured default is read: without a name the job form sends it.
        _, _, calls = self.s9s(without(create, "--cluster-name=") + ["--restart-nodes=os1"],
                               [dict(request_status="Ok", job=dict(job_id=42))],
                               environment=self.configured(7))
        self.assertEqual(calls[1]["cluster_id"], 7)
        answer = [dict(request_status="Ok")]
        _, _, plain = self.s9s(CREATE + ["--cloud-provider=s3"], answer)
        _, _, named = self.s9s(CREATE + ["--cloud-provider=s3", "--cluster-name=es1"], answer,
                               environment={"CMON_CLUSTER_ID": "7"})
        self.assertEqual(self.operations(named), [LOGIN, "snapshotRepository"])
        for call in (plain[1], named[1]):
            del call["request_created"]
        self.assertEqual(named[1], dict(plain[1], cluster_name="es1"))

    def test_delete_needs_the_cluster_id(self):
        """The delete request also names its cluster by cluster_id alone, so a
        --cluster-name without a --cluster-id is refused, also when
        CMON_CLUSTER_ID gives the id that would otherwise pick the cluster;
        with --cluster-id it is sent as before."""
        delete = without(DELETE, "--cluster-id=") + ["--cluster-name=es1"]
        for environment in ({}, {"CMON_CLUSTER_ID": "7"}, self.configured(7)):
            self.assertRefusedBeforeLogin(delete, DELETE_NO_ID, environment)
        _, _, calls = self.s9s(DELETE + ["--cluster-name=es1"], [dict(request_status="Ok")],
                               environment={"CMON_CLUSTER_ID": "7"})
        self.assertEqual(self.operations(calls), [LOGIN, "deleteSnapshotRepository"])
        self.assertEqual(calls[1]["cluster_id"], 1)

    def test_empty_cluster_id_sent_as_before_without_the_job(self):
        """The synchronous create and the delete keep the earlier release's
        behaviour for an empty --cluster-id: the request is sent with
        cluster_id 0 and the controller answers it."""
        for args, operation in ((CREATE + ["--cloud-provider=s3"], "snapshotRepository"),
                                (DELETE, "deleteSnapshotRepository")):
            with self.subTest(operation=operation):
                _, _, calls = self.s9s(without(args, "--cluster-id=") + ["--cluster-id="],
                                       [dict(request_status="Ok")])
                self.assertEqual(self.operations(calls), [LOGIN, operation])
                self.assertEqual(calls[1]["cluster_id"], 0)

    def test_created(self):
        out, err, calls = self.s9s(CREATE + ["--cloud-provider=s3"], [dict(request_status="Ok")])
        self.assertEqual(out, "Created.\n")
        self.assertEqual(err, "")
        self.assertEqual(self.operations(calls), [LOGIN, "snapshotRepository"])

    def test_refusal_names_the_option(self):
        # The controller's text once, on stderr where error_string goes, then the hint.
        out, err, _ = self.s9s(CREATE + ["--cloud-provider=s3"], [REFUSAL], code=2)
        self.assertEqual(out, "")
        self.assertEqual(err.splitlines(), [MESSAGE, HINT])
        out, err, _ = self.s9s(CREATE + ["--cloud-provider=s3", "--print-json"], [REFUSAL], code=2)
        reply = json.loads(out)
        self.assertEqual(reply["nodes_lacking_plugin"], ["os1", "os2"])
        self.assertEqual(reply["messages"], [MESSAGE])
        self.assertEqual(err, "")

    def test_refusal_with_more_messages_prints_the_error_once(self):
        """The entry of messages that repeats error_string is not printed
        again; the other messages are, and the JSON reply keeps them all."""
        refusal = dict(REFUSAL, messages=["Checked os1, os2.", MESSAGE])
        out, err, _ = self.s9s(CREATE + ["--cloud-provider=s3"], [refusal], code=2)
        self.assertEqual(out, "Checked os1, os2.\n")
        self.assertEqual(err.splitlines(), [MESSAGE, HINT])
        out, _, _ = self.s9s(CREATE + ["--cloud-provider=s3", "--print-json"], [refusal], code=2)
        self.assertEqual(json.loads(out)["messages"], ["Checked os1, os2.", MESSAGE])

    def test_hint_only_for_the_refusal_naming_the_job(self):
        """A reply listing nodes without naming the job, or a success reply,
        gets no --restart-nodes hint."""
        other = dict(REFUSAL, required_job_command="create_backup")
        _, err, _ = self.s9s(CREATE + ["--cloud-provider=s3"], [other], code=2)
        self.assertEqual(err.splitlines(), [MESSAGE])
        done = dict(request_status="Ok", nodes_lacking_plugin=["os1"],
                    required_job_command="create_snapshot_repository")
        out, err, _ = self.s9s(CREATE + ["--cloud-provider=s3"], [done])
        self.assertEqual((out, err), ("Created.\n", ""))

    def test_failure(self):
        out, err, _ = self.s9s(CREATE + ["--cloud-provider=s3"],
                               [dict(request_status="AccessDenied", error_string="Access denied.")],
                               code=3)
        self.assertEqual(out, "")
        self.assertEqual(err.splitlines(), ["Access denied."])

    def test_disconnect_prints_the_error_reply(self):
        """The controller closes the connection after the login: the CLI
        prints the error reply as every other request does, and exits 2."""
        no_data = NO_DATA.format(port=self.server.server_port)
        # The delete path prints the error itself and again with the reply.
        for args, plain_lines, json_lines in ((CREATE + ["--cloud-provider=s3"], 1, 0),
                                              (DELETE, 2, 1)):
            with self.subTest(args=args[0]):
                out, err, calls = self.s9s(args, [DISCONNECT], code=2)
                self.assertEqual(len(calls), 2)
                self.assertEqual(out, "")
                self.assertEqual(len(err.splitlines()), plain_lines, err)
                for line in err.splitlines():
                    self.assertTrue(line.startswith(no_data), line)
                out, err, _ = self.s9s(args + ["--print-json"], [DISCONNECT], code=2)
                reply = json.loads(out)
                self.assertEqual(set(reply), {"error_string", "request_status"})
                self.assertEqual(reply["request_status"], "ConnectError")
                self.assertTrue(reply["error_string"].startswith(no_data), reply)
                self.assertEqual(len(err.splitlines()), json_lines, err)
                for line in err.splitlines():
                    self.assertEqual(line, reply["error_string"])

    def test_job(self):
        out, err, calls = self.s9s(CREATE + ["--cloud-provider=s3", "--restart-nodes=os1,os2"],
                                   [dict(request_status="Ok", job=dict(job_id=42))])
        self.assertEqual(out, "Job with ID 42 registered.\n")
        self.assertEqual(self.operations(calls), [LOGIN, "createJobInstance"])
        spec = calls[1]["job"]["job_spec"]
        self.assertEqual(spec["command"], "create_snapshot_repository")
        self.assertEqual(spec["job_data"]["nodes_to_restart"], ["os1", "os2"])
        self.assertNotIn("allow_downtime", spec["job_data"])
        out, err, calls = self.s9s(
            CREATE + ["--cloud-provider=s3", "--restart-nodes=os1", "--allow-downtime"],
            [dict(request_status="Ok", job=dict(job_id=43))])
        self.assertEqual(out, "Job with ID 43 registered.\n")
        self.assertIs(calls[1]["job"]["job_spec"]["job_data"]["allow_downtime"], True)

    def test_job_wait(self):
        args = CREATE + ["--cloud-provider=s3", "--restart-nodes=os1", "--wait"]
        for status, code in (("FINISHED", 0), ("FAILED", 1)):
            with self.subTest(status=status):
                job = dict(job_id=42, status=status, job_spec={}, title="t", progress_percent=100)
                # The wait reads the job once for its state and once more when it ended.
                out, err, calls = self.s9s(args, [dict(request_status="Ok", job=dict(job_id=42))]
                                           + [dict(request_status="Ok", job=job)] * 2, code=code)
                self.assertEqual(self.operations(calls),
                                 [LOGIN, "createJobInstance", "getJobInstance", "getJobInstance"])
                self.assertEqual({c["job_id"] for c in calls[2:]}, {42})

    def test_restart_nodes_needs_the_list(self):
        for value in (["--restart-nodes"], ["--restart-nodes="]):
            with self.subTest(value=value):
                out, err, calls = self.s9s(CREATE + ["--cloud-provider=s3", *value], code=6)
                self.assertEqual(calls, [])
                self.assertIn(NO_LIST, err)

    def test_refused_by_the_client_is_bad_options(self):
        self.assertRefusedBeforeLogin(
            without(CREATE, "--cluster-id=") + ["--cloud-provider=s3"],
            "The cluster ID or the cluster name must be specified.")
        self.assertRefusedBeforeLogin(without(DELETE, "--cluster-id="),
                                      "The cluster id must be specified. Use: --cluster-id")
        self.assertRefusedBeforeLogin(without(DELETE, "--snapshot-repository="), NAME)

    def test_deleted(self):
        out, err, calls = self.s9s(DELETE, [dict(request_status="Ok")])
        self.assertEqual((out, err), ("Deleted.\n", ""))
        self.assertEqual(self.operations(calls), [LOGIN, "deleteSnapshotRepository"])
        out, err, _ = self.s9s(DELETE, [dict(request_status="InvalidRequest",
                                             error_string="Not found.")], code=2)
        self.assertEqual((out, err), ("", "Not found.\n"))


if __name__ == "__main__":
    unittest.main()
