#!/usr/bin/env python3
"""Offline administrator certificate actions on the pinned elastic transport."""
import json
import os
import select
import subprocess
import threading
import unittest

import ut_elastic_cli
from ut_elastic_cli import BINARY

VENDOR = "--vendor=opensearch"
ENABLE = "--admin-cert=enable"
CHECK = "--admin-cert=check"
RENEW = "--admin-cert=renew"
REMOVE = "--admin-cert=remove"


OK = {"request_status": "Ok"}
DENIED = {"request_status": "AccessDenied"}
MEMBERS = [dict(class_name="CmonElasticHost", hostname=h, hostId=i) for i, h in enumerate("abc", 1)]
CLUSTER = dict(cluster_id=8, cluster_type="ELASTIC", vendor="opensearch",
               hosts=MEMBERS + [dict(class_name="CmonHost", hostname="helper")])
INFO = dict(OK, cluster=CLUSTER)
CREATE = dict(OK, job=dict(job_id=17, cluster_id=8, status="DEFINED"))
FINISH = dict(OK, job=dict(job_id=17, cluster_id=8, status="FINISHED"))


class AdminCertificate(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        ut_elastic_cli.Elastic.setUpClass.__func__(cls)

    def invoke(self, args, answers=(), code=0, human=False, change_pin=False):
        self.server.calls, self.server.answers = [], list(answers)
        self.server.challenge = os.urandom(20).hex()
        self.server.change_pin, self.server.reject_login = change_pin, False
        proc = subprocess.run([BINARY, "elastic", *self.common, *args,
                               *([] if human else ["--json"])],
                              env=dict(os.environ, HOME=str(self.home), CMON_CONTROLLER="https://wrong:9444"),
                              capture_output=True, text=True, timeout=10)
        self.stderr = proc.stderr
        self.assertNotIn("private-token", proc.stdout + proc.stderr)
        self.assertEqual(proc.returncode, code, (proc.stdout, proc.stderr))
        self.assertFalse(self.server.answers)
        if code == 6:
            self.assertFalse(self.server.calls)
            self.assertIn("--vendor=opensearch", proc.stderr)
            self.assertIn("--admin-cert=", proc.stderr)
            return
        if human:
            return proc.stdout
        data = json.loads(proc.stdout)
        self.assertEqual(data["exit_code"], code)
        return data

    def test_requires_explicit_vendor_and_action(self):
        config = self.home / ".s9s"
        config.mkdir(exist_ok=True)
        (config / "s9s.conf").write_text("[global]\nvendor=opensearch\n")
        for args in ([ENABLE], ["--vendor=elasticsearch", CHECK],
                     [VENDOR, "--admin-cert=bogus"], [VENDOR, ENABLE, REMOVE],
                     [VENDOR, VENDOR, ENABLE], [VENDOR, RENEW, "--list-users"],
                     ["--opensearch", ENABLE]):
            with self.subTest(args=args):
                self.invoke(args, code=6)


    def test_requires_action_specific_options(self):
        for args in ([CHECK, "--wait"], [CHECK, "--force"], [CHECK, "--expire-days=7"],
                     [REMOVE, "--expire-days=7"], [ENABLE, "--force=false"],
                     [RENEW, "--wait", "--wait"], [ENABLE, "--index=orders:read"],
                     [ENABLE, "--password-stdin"], [CHECK, "--name=reader"]):
            with self.subTest(args=args):
                self.invoke([VENDOR, *args], code=6)
        for days in ("", "6", "3651", "7.1", "-7", "8days", "4294967303"):
            with self.subTest(days=days):
                self.invoke([VENDOR, ENABLE, "--expire-days=" + days], code=6)

    def test_job_command_consent_and_wait(self):
        for action, command, days in ((ENABLE, "enable", 7), (RENEW, "renew", 3650),
                                      (REMOVE, "remove", None)):
            args = [VENDOR, action, "--force", "--wait"]
            expected = {"force": True}
            if days:
                args.append(f"--expire-days={days}")
                expected["expire_days"] = days
            result = self.invoke(args, [INFO, CREATE, FINISH])
            self.assertEqual((result["job_id"], result["status"]), (17, "FINISHED"))
            self.assertIn(f"https://127.0.0.1:{self.server.server_port}", self.stderr)
            self.assertIn("17", self.stderr)
            lookup, submit, poll = self.server.calls[2:]
            self.assertEqual((lookup[0], lookup[1]["operation"], lookup[1]["cluster_id"]),
                             ("/v2/clusters/", "getClusterInfo", 8))
            self.assertEqual((submit[0], submit[1]["operation"], submit[1]["cluster_id"]),
                             ("/v2/jobs/", "createJobInstance", 8))
            # Match the complete create_job envelope used by the controller
            # fixture. CMON refuses a job missing the instance discriminator
            # before examining the command or creating a job ID.
            payload = {k: v for k, v in submit[1].items() if k not in ("request_id", "request_created")}
            self.assertEqual(payload, dict(
                operation="createJobInstance", class_name="CmonRpcRequest", cluster_id=8,
                job=dict(class_name="CmonJobInstance", title=command + " OpenSearch administrator certificate",
                         job_spec=dict(command=command + "_admin_certificate", job_data=expected))))
            self.assertEqual((poll[0], poll[1]["operation"], poll[1]["job_id"], poll[1]["cluster_id"]),
                             ("/v2/jobs/", "getJobInstance", 17, 8))

    def test_refusals(self):
        reason = "Changing administrator access requires a restart of every node."
        for action in (ENABLE, RENEW, REMOVE):
            failed = dict(OK, job=dict(job_id=17, cluster_id=8, status="FAILED", status_text=reason))
            result = self.invoke([VENDOR, action, "--wait"], [INFO, CREATE, failed], 1)
            self.assertEqual(result["message"], reason)
            self.assertEqual(self.server.calls[3][1]["job"]["job_spec"]["job_data"], {"force": False})

    def test_wait_surfaces_restart_reason_from_job_log(self):
        reason = "Changing administrator access requires a restart of every node. No node was changed. To allow this, run the job with force."
        failed = dict(OK, job=dict(job_id=17, cluster_id=8, status="FAILED", status_text="Job failed."))
        failure = dict(job_id=17, message_status="JOB_FAILED", message_text=reason)
        log = dict(failed, messages=[dict(failure, job_id=99, message_text="Wrong job"),
                                     dict(failure, message_text="Job failed."), failure])
        result = self.invoke([VENDOR, REMOVE, "--wait"], [INFO, CREATE, failed, log], 1)
        self.assertEqual(result["message"], reason)
        enable = ("The job writes plugins.security.authcz.admin_dn into opensearch.yml "
                  "and restarts the nodes that do not accept the administrator certificate, "
                  "one at a time. No node was changed. To allow it, run the job with force.")
        log = dict(failed, messages=[dict(failure, message_text=enable + " private-token")])
        result = self.invoke([VENDOR, ENABLE, "--wait"], [INFO, CREATE, failed, log], 1)
        for fragment in ("No node was changed", "restart", "force"):
            self.assertIn(fragment, result["message"])
        self.assertEqual(self.server.calls[-1][0], "/v2/jobs/")
        query = self.server.calls[-1][1]
        self.assertEqual((query["operation"], query["job_id"], query["cluster_id"], query["log_level"]),
                         ("getJobLog", 17, 8, "FAILED"))

    def test_admin_completion(self):
        def complete(*words):
            script = 'source "$1"; shift; COMP_WORDS=(s9s "$@"); COMP_CWORD=$#; _s9s; echo "${COMPREPLY[@]}"'
            result = subprocess.run(["bash", "-c", script, "bash",
                                     BINARY.parents[1] / "doc" / "s9s_completion", "elastic", *words],
                                    check=True, capture_output=True, text=True)
            return result.stdout.split()

        self.assertIn(VENDOR, complete("--vend"))
        self.assertIn(ENABLE, complete(VENDOR, "--admin"))
        self.assertIn("--force", complete(VENDOR, RENEW, "--fo"))
        self.assertIn("--expire-days=", complete(VENDOR, ENABLE, "--ex"))
        self.assertNotIn("--force", complete(VENDOR, CHECK, ""))
        self.assertNotIn("--expire-days=", complete(VENDOR, REMOVE, ""))
        self.assertNotIn(VENDOR, complete("--list-users", ""))
        split = ["--user", "=", "renew", "--admin-cert", "="]
        self.assertNotIn("--force", complete(*split, "check", ""))
        self.assertNotIn("--expire-days=", complete(*split, "remove", ""))
        self.assertIn("--expire-days=", complete(*split, "renew", ""))

    def test_submit_once(self):
        args = [VENDOR, ENABLE, "--force"]
        result = self.invoke(args, [INFO, CREATE])
        self.assertEqual(result["status"], "SUBMITTED")
        self.assertIn("17", result["message"])
        self.assertIn(f"https://127.0.0.1:{self.server.server_port}", result["message"])
        self.assertNotIn("s9s job", result["message"])
        self.assertIn("credentials scoped to", result["message"])
        self.assertIn("verify", result["message"].lower())
        self.assertNotIn("s9s job", (BINARY.parents[1] / "doc" / "s9s-elastic.1").read_text())
        for lost in (b"", OK, dict(OK, job=dict(job_id=0, cluster_id=8)),
                     b"HTTP/1.0 302 Found\r\nLocation: /v2/jobs/\r\nContent-Length: 0\r\n\r\n"):
            self.invoke(args, [INFO, lost], 7)
            self.assertEqual(len(self.server.calls), 4)
        self.invoke(args, [INFO], 5, change_pin=True)
        self.assertEqual(len(self.server.calls), 3)

    def test_receipt_before_first_poll_returns(self):
        reached, release = threading.Event(), threading.Event()

        class HeldPoll(list):
            def pop(self, index):
                response = super().pop(index)
                if response is FINISH:
                    reached.set()
                    release.wait(10)
                return response

        self.server.calls, self.server.answers = [], HeldPoll([INFO, CREATE, FINISH])
        self.server.challenge = os.urandom(20).hex()
        self.server.change_pin, self.server.reject_login = False, False
        with subprocess.Popen([BINARY, "elastic", *self.common, VENDOR, ENABLE, "--wait",
                               "--force", "--json"], cwd=BINARY.parents[1], env=dict(os.environ, HOME=str(self.home)),
                              stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True) as proc:
            try:
                self.assertTrue(reached.wait(5))
                self.assertIsNone(proc.poll())
                self.assertTrue(select.select([proc.stderr], [], [], 2)[0])
                notice = proc.stderr.readline()
                self.assertIn("17", notice)
                self.assertIn(f"https://127.0.0.1:{self.server.server_port}", notice)
            finally:
                release.set()
                output, _ = proc.communicate(timeout=5)
            self.assertEqual(json.loads(output)["status"], "FINISHED")

    def test_no_renewal_advice_for_node_tls_errors(self):
        for reason in ("TLS handshake failed: server certificate expired", "Certificate expired.",
                       "The server certificate is not yet valid"):
            rejected = dict(request_status="InvalidRequest", error_string=reason)
            result = self.invoke([VENDOR, CHECK], [INFO, rejected, INFO], 2)
            self.assertNotIn("--admin-cert=renew", result["message"])
            self.assertNotIn("administrator certificate is not yet valid", result["message"])

    def test_wait_fails_closed(self):
        for response in (DENIED, b"", dict(OK, job=dict(FINISH["job"], job_id=19)),
                         dict(OK, job=dict(FINISH["job"], cluster_id=9)), OK):
            result = self.invoke([VENDOR, REMOVE, "--force", "--wait"],
                                 [INFO, CREATE, response], 7)
            self.assertEqual(result["job_id"], 17)
            self.assertEqual(len(self.server.calls), 5)
        aborted = dict(OK, job=dict(FINISH["job"], status="ABORTED"))
        self.invoke([VENDOR, ENABLE, "--force", "--wait"], [INFO, CREATE, aborted], 1)
        running = dict(OK, job=dict(FINISH["job"], status="RUNNING"))
        self.invoke([VENDOR, ENABLE, "--force", "--wait"], [INFO, CREATE, running, FINISH])

    def test_open_search_only(self):
        for action in (ENABLE, CHECK, RENEW, REMOVE):
            wrong = dict(OK, cluster=dict(CLUSTER, vendor="elasticsearch"))
            result = self.invoke([VENDOR, action], [wrong], 2)
            self.assertIn("OpenSearch only", result["message"])
            self.assertEqual(len(self.server.calls), 3)
        for invalid in (dict(CLUSTER, cluster_id=9), dict(CLUSTER, vendor=""),
                        dict(CLUSTER, cluster_type="MYSQLCLUSTER"), {}):
            self.invoke([VENDOR, REMOVE, "--force"], [dict(OK, cluster=invalid)], 8)
            self.assertEqual(len(self.server.calls), 3)

    def test_denied_or_missing(self):
        for reply, code in ((DENIED, 3), ({"request_status": "ObjectNotFound"}, 4)):
            for answers in ([reply], [INFO, reply]):
                result = self.invoke([VENDOR, CHECK], answers, code)
                self.assertNotIn("nodes", result)

    def test_check(self):
        result = self.invoke([VENDOR, CHECK], [INFO, OK, INFO])
        self.assertEqual(result["nodes"], [dict(hostname=h, status="accepted") for h in "abc"])
        before, check, after = self.server.calls[2:]
        self.assertTrue(before[1]["with_hosts"] and after[1]["with_hosts"])
        self.assertTrue(before[1].get("refresh_now") and after[1].get("refresh_now"))
        self.assertEqual((check[0], check[1]["operation"], check[1]["cluster_id"]),
                         ("/v2/backup/", "checkAdminCertificateAccepted", 8))
        refused = dict(request_status="InvalidRequest", nodes_not_accepting_admin_certificate=["b"],
                       unreachable_nodes=["c"])
        partial = self.invoke([VENDOR, CHECK], [INFO, refused, INFO], 2)
        self.assertEqual(partial["nodes"], [dict(hostname="a", status="unknown"),
                                            dict(hostname="b", status="refusing"),
                                            dict(hostname="c", status="unreachable")])
        reason = "No administrator certificate for this cluster."
        disabled = dict(request_status="InvalidRequest", error_string=reason,
                        nodes_not_accepting_admin_certificate=list("abc"))
        output = self.invoke([VENDOR, CHECK], [INFO, disabled, INFO], 2, human=True)
        self.assertEqual(output.count(reason), 1)
        self.assertIn("a: refusing", output)
        expired = dict(request_status="InvalidRequest", error_string="The administrator certificate in cmon's certificate store expired on 2026-01-01.")
        result = self.invoke([VENDOR, CHECK], [INFO, expired, INFO], 2)
        self.assertEqual(result["message"], "Certificate expired. Use --admin-cert=renew with --force.")
        self.assertNotIn("accepted", json.dumps(result))

    def test_never_infer_acceptance_from_incomplete_evidence(self):
        changed = dict(OK, cluster=dict(CLUSTER, hosts=MEMBERS[:2]))
        for answers in ([INFO, OK, changed], [dict(OK, cluster=dict(CLUSTER, hosts=[]))],
                        [INFO, dict(OK, unreachable_nodes=["c"]), INFO],
                        [INFO, dict(OK, nodes_not_accepting_admin_certificate="b"), INFO],
                        [INFO, dict(request_status="InvalidRequest", unreachable_nodes=["missing"]), INFO],
                        [INFO, dict(request_status="InvalidRequest", unreachable_nodes=["b"],
                                    nodes_not_accepting_admin_certificate=["b"]), INFO]):
            result = self.invoke([VENDOR, CHECK], answers, 8)
            self.assertNotIn("nodes", result)

    def test_replaced_member(self):
        changed = [dict(MEMBERS[0], hostId=99), *MEMBERS[1:]]
        result = self.invoke([VENDOR, CHECK], [INFO, OK, dict(OK, cluster=dict(CLUSTER, hosts=changed))], 8)
        self.assertNotIn("nodes", result)

    def test_preserve_check_error_when_inventory_lost(self):
        expired = dict(request_status="InvalidRequest", error_string="The administrator certificate in cmon's certificate store expired on 2026-01-01.")
        result = self.invoke([VENDOR, CHECK], [INFO, expired, b""], 5)
        self.assertIn("expired", result["message"])
        self.assertIn("inventory_error", result)
        self.assertNotIn("nodes", result)
        changed = dict(OK, cluster=dict(CLUSTER, hosts=MEMBERS[:2]))
        result = self.invoke([VENDOR, CHECK], [INFO, expired, changed], 8)
        self.assertIn("expired", result["message"])
        self.assertIn("changed", result["inventory_error"])
        self.assertNotIn("nodes", result)

    def test_diagnostics_do_not_repeat_credentials(self):
        detail = "https://alice:private-token@host"
        for human in (False, True):
            error = dict(request_status="InvalidRequest", error_string=detail)
            self.invoke([VENDOR, CHECK], [INFO, error, INFO], 2, human)
            job = dict(FINISH["job"], status="FAILED", status_text=detail)
            failed = dict(OK, job=job)
            self.invoke([VENDOR, RENEW, "--force", "--wait"], [INFO, CREATE, failed], 1, human)
            log = dict(failed, messages=[dict(job_id=17, message_text="restart force " + detail)])
            self.invoke([VENDOR, RENEW, "--wait"], [INFO, CREATE, failed, log], 1, human)

    def test_help(self):
        for command in ("elastic", "backup"):
            help_text = subprocess.check_output([BINARY, command, "--help"], text=True)
            self.assertIn("s9s elastic --vendor=opensearch --admin-cert=enable", help_text)
            for word in ("check", "renew", "remove", "--force", "--expire-days"):
                self.assertIn(word, help_text)
        self.assertNotIn("Elasticsearch only", " ".join(help_text.split()))


if __name__ == "__main__":
    unittest.main()
