#!/usr/bin/env python3
"""Exercise backup creation and job cloning against the loopback controller."""
import json
import unittest
from pathlib import Path

from ut_snapshot_repository_cli import LOGIN, Loopback, without

FLAG = "--elastic-upgrade-backup"
METHOD = "elasticsearch-snapshot"
CREATE = ["--create", "--cluster-id=1", "--nodes=os1:9200",
          "--snapshot-repository=my_s3_repo"]
UPGRADE = CREATE + [FLAG]
CLUSTER = dict(cluster_id=1, cluster_name="search", cluster_type="ELASTIC",
               vendor="opensearch", elastic_upgrade_supported=True)
INFO = dict(request_status="Ok", cluster=CLUSTER)
CREATED = dict(request_status="Ok", job=dict(job_id=42))
CLONE = ["--clone", "--job-id=17"]
WARNING = ("OpenSearch upgrade only. Includes hidden indices and omits global state. "
           "Only .opendistro_security is excluded. Do not use with a custom Security "
           "index name because its data may be included. Export Security separately. "
           "Recovery requires vendor-native tools.")


def source(data):
    return dict(request_status="Ok", total=1,
                job=dict(job_id=17, job_spec=dict(command="backup", job_data=data)))


class UpgradeBackup(Loopback):
    def test_opt_in_and_wait(self):
        finished = dict(request_status="Ok", job=dict(job_id=42, status="FINISHED",
                                                      job_spec={}, title="t", progress_percent=100))
        _, err, calls = self.s9s(UPGRADE + ["--wait"], [INFO, CREATED, finished, finished])
        self.assertEqual(self.operations(calls), [LOGIN, "getClusterInfo", "createJobInstance",
                                                  "getJobInstance", "getJobInstance"])
        self.assertEqual(calls[1]["cluster_id"], 1)
        self.assertEqual(calls[2]["cluster_id"], 1)
        spec = calls[2]["job"]["job_spec"]
        self.assertEqual(spec["command"], "backup")
        data = spec["job_data"]
        self.assertIs(data["elastic_upgrade_backup"], True)
        self.assertNotIn("backup_method", data)
        self.assertEqual(data["hostname"], "os1")
        self.assertEqual(data["port"], 9200)
        self.assertEqual(data["snapshot_repository"], "my_s3_repo")
        self.assertNotIn("elastic_exclude_security", data)
        self.assertNotIn("verify_backup", data)
        self.assertIn(WARNING, err)

    def test_name_binds_id_and_json_is_clean(self):
        args = without(UPGRADE, "--cluster-id") + ["--backup-method=" + METHOD]
        out, err, calls = self.s9s(args + ["--cluster-name=search", "--print-json"],
                                   [INFO, CREATED], environment=self.configured(99))
        self.assertEqual(json.loads(out)["job"]["job_id"], 42)
        self.assertIn(WARNING, err)
        self.assertEqual(calls[1]["cluster_name"], "search")
        self.assertNotIn("cluster_id", calls[1])
        self.assertEqual(calls[2]["cluster_id"], 1)
        self.assertNotIn("cluster_name", calls[2])
        data = calls[2]["job"]["job_spec"]["job_data"]
        self.assertIs(data["elastic_upgrade_backup"], True)
        self.assertNotIn("backup_method", data)

    def test_no_config_opt_in_or_extra_read(self):
        env = self.configured(1)
        Path(env["S9S_USER_CONFIG"]).write_text("[global]\nelastic_upgrade_backup = true\n")
        _, err, calls = self.s9s(CREATE, [CREATED], environment=env)
        self.assertEqual(self.operations(calls), [LOGIN, "createJobInstance"])
        data = calls[1]["job"]["job_spec"]["job_data"]
        self.assertNotIn("elastic_upgrade_backup", data)
        self.assertNotIn("backup_method", data)
        self.assertNotIn(WARNING, err)

    def test_rejects_unverified_target(self):
        cases = [dict(INFO, cluster=dict(CLUSTER, **change)) for change in (
            dict(vendor="elasticsearch"), dict(vendor=""), dict(cluster_type="MYSQL"),
            dict(cluster_id=2), dict(cluster_id="1"), dict(elastic_upgrade_supported=False),
            dict(elastic_upgrade_supported="true"), dict(elastic_upgrade_supported=1))]
        for key in ("vendor", "elastic_upgrade_supported"):
            cases.append(dict(INFO, cluster={k: v for k, v in CLUSTER.items() if k != key}))
        cases.extend([dict(cluster=CLUSTER), dict(INFO, requestStatus="Ok", request_status="Error"),
                      dict(INFO, clusters=[CLUSTER]), dict(request_status="Ok")])
        for answer in cases:
            with self.subTest(answer=answer):
                _, err, calls = self.s9s(UPGRADE, [answer], code=2)
                self.assertEqual(self.operations(calls), [LOGIN, "getClusterInfo"])
                self.assertIn("OpenSearch", err)
        _, _, calls = self.s9s(without(UPGRADE, "--cluster-id") + ["--cluster-name=other"],
                               [INFO], code=2)
        self.assertEqual(self.operations(calls), [LOGIN, "getClusterInfo"])

    def test_incompatible_arguments(self):
        for option in ("--recurrence=* * * * *", "--schedule=2030-01-01T12:00:00",
                       "--test-server=os2", "--backup-method=", "--backup-method=pgdump", "--databases=logs",
                       "--include-tables=x", "--exclude-tables=x", "--schemas=x",
                       "--exclude-schemas=x", "--schema-only", "--data-only",
                       "--elastic-exclude-security", "--elastic-restore-indices=x",
                       "--nodes=os1,os2", "--cluster-id=1oops", "--cluster-name=search",
                       "--cloud-only", "--backup-repo=repo1", "false", FLAG + "=false"):
            with self.subTest(option=option):
                _, _, calls = self.s9s(UPGRADE + [option], code=6)
                self.assertEqual(calls, [])
        for args in [CREATE + ["--elastic-upgrade"]] + [without(UPGRADE, key) for key in
                     ("--nodes", "--snapshot-repository", "--cluster-id")] + [
                         [FLAG, action] for action in ("--restore", "--create-schedule",
                                                      "--list", "--verify", "--delete")]:
            with self.subTest(args=args):
                _, _, calls = self.s9s(args, code=6)
                self.assertEqual(calls, [])

    def test_configured_conflict(self):
        env = self.configured(1)
        for setting in ("backup_method = pgdump", "test_server = host", "schedule = tomorrow",
                        "recurrence = daily", "include_schemas = logs", "elastic_exclude_security = true"):
            with self.subTest(setting=setting):
                Path(env["S9S_USER_CONFIG"]).write_text("[global]\n" + setting + "\n")
                _, err, calls = self.s9s(UPGRADE, code=2,
                                         environment=env)
                self.assertEqual(self.operations(calls), [LOGIN])
                self.assertIn(FLAG, err)

    def test_refuse_clone(self):
        encoded = source(dict(elastic_upgrade_backup=True))
        encoded["job"]["job_spec"] = json.dumps(encoded["job"]["job_spec"])
        for answer in (source(dict(elastic_upgrade_backup=True)), encoded,
                       source(dict(elastic_upgrade_backup="false")), source(None),
                       dict(source({}), job=dict(job_id=17)),
                       dict(source({}), job=dict(job_id=17, job_spec=dict(command="backup"))),
                       dict(source({}), total=2), dict(source({}), requestStatus="Error"), dict(source({}), jobs=[]),
                       dict(source({}), job=dict(source({})["job"], job_id=18))):
            with self.subTest(answer=answer):
                _, err, calls = self.s9s(CLONE, [answer], code=2, mode="job")
                self.assertEqual(self.operations(calls), [LOGIN, "getJobInstance"])
                self.assertEqual(calls[1]["job_id"], 17)
                if answer == source(dict(elastic_upgrade_backup=True)):
                    self.assertIn("s9s backup --create", err)

    def test_normal_clone(self):
        plain = source({})
        encoded = source({})
        encoded["job"]["job_spec"] = json.dumps(plain["job"]["job_spec"])
        other = source({})
        other["job"]["job_spec"] = dict(command="restart")
        for answer in (plain, encoded, other, source(dict(elastic_upgrade_backup=False))):
            with self.subTest(answer=answer):
                _, _, calls = self.s9s(CLONE, [answer, CREATED], mode="job")
                self.assertEqual(self.operations(calls), [LOGIN, "getJobInstance", "cloneJobInstance"])
                self.assertEqual([c["job_id"] for c in calls[1:]], [17, 17])

    def test_explicit_selector(self):
        args = without(UPGRADE, "--cluster-id")
        for value in ("1oops", "1"):
            with self.subTest(value=value):
                _, _, calls = self.s9s(args, code=6, environment={"CMON_CLUSTER_ID": value})
                self.assertEqual(calls, [])
        _, _, calls = self.s9s(args + ["--cluster-name=search"], [INFO, CREATED],
                               environment={"CMON_CLUSTER_ID": "99"})
        self.assertNotIn("cluster_id", calls[1])
        self.assertEqual(calls[2]["cluster_id"], 1)

    def test_broken_config(self):
        env = self.configured(1)
        Path(env["S9S_USER_CONFIG"]).write_text("[broken\n")
        _, _, calls = self.s9s(UPGRADE, code=6, environment=env)
        self.assertEqual(calls, [])

    def test_lookup_error(self):
        denied = dict(request_status="AccessDenied", error_string="Cannot read source")
        for args, mode, operation in ((UPGRADE, "backup", "getClusterInfo"),
                                      (CLONE, "job", "getJobInstance")):
            with self.subTest(mode=mode):
                _, err, calls = self.s9s(args, [denied], code=3, mode=mode)
                self.assertEqual(self.operations(calls), [LOGIN, operation])
                self.assertIn("Cannot read source", err)

    def test_clone_lookup_private(self):
        examples = Path(self.home) / "examples"
        examples.mkdir()
        job = source(dict(shell_command="echo clone-private-sentinel"))
        job["job"]["job_spec"]["command"] = "execute"
        final = dict(job, job=dict(job["job"], job_id=42))
        out, err, _ = self.s9s(CLONE + ["--print-json"], [job, final], mode="job",
                               environment={"S9S_DEBUG_SAVE_REQUEST_EXAMPLES": str(examples)})
        self.assertEqual(json.loads(out)["job"]["job_id"], 42)
        self.assertNotIn("clone-private-sentinel", out + err)
        for path in examples.iterdir():
            self.assertNotIn("clone-private-sentinel", path.read_text())
        self.assertTrue((examples / "Ok-cloneJobInstance-rep.json").exists())
        self.assertFalse((examples / "Ok-getJobInstance-rep.json").exists())

    def test_unconfirmed_registration(self):
        replies = [dict(request_status="Ok", job=dict(job_id=value))
                   for value in (0, -1, "42", True, 2147483648)]
        replies.extend([dict(request_status="Ok"), {}, "disconnect",
                        dict(CREATED, requestStatus="Ok", request_status="AccessDenied")])
        for reply in replies:
            with self.subTest(reply=reply):
                _, err, calls = self.s9s(UPGRADE, [INFO, reply], code=2)
                self.assertIn("Check jobs before retrying", err)
                self.assertEqual(self.operations(calls), [LOGIN, "getClusterInfo", "createJobInstance"])

    def test_redirect_not_replayed(self):
        leader = dict(role="leader", hostname="localhost", port=self.server.server_port)
        redirect = dict(request_status="Redirect", controllers=dict(next=leader))
        _, err, calls = self.s9s(UPGRADE, [INFO, redirect], code=2)
        self.assertEqual(self.operations(calls), [LOGIN, "getClusterInfo", "createJobInstance"])
        self.assertIn("Check jobs before retrying", err)

    def test_poll_failure(self):
        denied = dict(request_status="AccessDenied", error_string="No access")
        for option, operation in (("--wait", "getJobInstance"), ("--log", "getJobLog")):
            with self.subTest(option=option):
                _, _, calls = self.s9s(UPGRADE + [option], [INFO, CREATED] + [denied] * 5, code=2)
                self.assertEqual(self.operations(calls), [LOGIN, "getClusterInfo", "createJobInstance"]
                                 + [operation] * 4 + ["getJobInstance"])

    def test_clone_ambiguous_or_escaped_keys(self):
        for fields in (r'"elastic\u005fupgrade_backup":true',
                       '"elastic_upgrade_backup":true,"elastic_upgrade_backup":false'):
            spec = '{"command":"backup","job_data":{' + fields + '}}'
            envelope = source({})
            envelope["job"]["job_spec"] = spec
            raw = json.dumps(source({})).replace('"job_data": {}', '"job_data": {' + fields + '}')
            for answer in (envelope, raw.encode()):
                with self.subTest(answer=answer):
                    _, _, calls = self.s9s(CLONE, [answer], code=2, mode="job")
                    self.assertEqual(self.operations(calls), [LOGIN, "getJobInstance"])

    def test_poll_wrong_job(self):
        wrong = source(dict(shell_command="echo poll-private-sentinel"))
        wrong["job"]["status"] = "FINISHED"
        for option in ("--wait", "--log"):
            with self.subTest(option=option):
                examples = Path(self.home) / option
                examples.mkdir()
                out, err, _ = self.s9s(UPGRADE + [option], [INFO, CREATED] + [wrong] * 5, code=2,
                                      environment={"S9S_DEBUG_SAVE_REQUEST_EXAMPLES": str(examples)})
                self.assertNotIn("poll-private-sentinel", out + err)
                self.assertIn("job 42", err)
                for path in examples.iterdir():
                    self.assertNotIn("poll-private-sentinel", path.read_text())

    def test_reauthenticate_before_poll(self):
        stale = dict(request_status="AuthRequired", job=dict(job_id=99, status="FINISHED"))
        failed = dict(request_status="Ok", job=dict(job_id=42, status="FAILED"))
        for option in ("--wait", "--log"):
            with self.subTest(option=option):
                _, _, calls = self.s9s(UPGRADE + [option],
                                       [INFO, CREATED, stale, failed, failed], code=1)
                self.assertEqual(calls[4]["operation"], LOGIN)
                self.assertEqual(calls[5]["job_id"], 42)

    def test_repository_must_be_explicit(self):
        env = self.configured(1)
        Path(env["S9S_USER_CONFIG"]).write_text("[global]\nsnapshot_repository = implicit\n")
        args = without(UPGRADE, "--snapshot-repository")
        _, err, calls = self.s9s(args, code=6, environment=env)
        self.assertEqual(calls, [])
        self.assertIn("--snapshot-repository", err)
        _, _, calls = self.s9s(UPGRADE, [INFO, CREATED], environment=env)
        self.assertEqual(calls[-1]["job"]["job_spec"]["job_data"]["snapshot_repository"],
                         "my_s3_repo")

    def test_duplicate_fields(self):
        info = json.dumps(INFO).replace('"elastic_upgrade_supported": true',
                                        '"elastic_upgrade_supported": false,'
                                        '"elastic_upgrade_supported": true')
        created = b'{"request_status":"Ok","job":{"job_id":0,"job_id":42}}'
        for answers, operations in (([info.encode()], [LOGIN, "getClusterInfo"]),
                                    ([INFO, created], [LOGIN, "getClusterInfo", "createJobInstance"])):
            with self.subTest(answers=answers):
                _, _, calls = self.s9s(UPGRADE, answers, code=2)
                self.assertEqual(self.operations(calls), operations)

    def test_poll_ambiguous_status(self):
        for reply in [dict(requestStatus="Ok", request_status="AccessDenied",
                           job=dict(job_id=42, status="FINISHED")),
                      b'{"request_status":"Ok","job":{"job_id":42,"status":"FAILED",'
                      b'"status":"FINISHED"}}']:
            for option in ("--wait", "--log"):
                with self.subTest(option=option, reply=reply):
                    # The last read checks for an allocated cluster ID after polling.
                    self.s9s(UPGRADE + [option], [INFO, CREATED] + [reply] * 4 + [CREATED], code=2)

    def test_escaped_job_spec_redacted(self):
        job = dict(job_id=42, status="FINISHED", job_spec=dict(job_data=dict(
            shell_command="echo escaped-sentinel")))
        reply = json.dumps(dict(request_status="Ok", job=job)).replace("job_spec", r"job\u005fspec").encode()
        for mode, args, answers in (("job", CLONE, [source({}), reply]),
                                     ("backup", UPGRADE + ["--wait"], [INFO, CREATED, reply])):
            with self.subTest(mode=mode):
                out, err, _ = self.s9s(args + ["--print-json"], answers, mode=mode)
                self.assertIn("42", out)
                self.assertNotIn("escaped-sentinel", out + err)

    def test_help(self):
        out, err, calls = self.s9s(["--help"])
        self.assertEqual(calls, [])
        self.assertIn(FLAG, out + err)
        self.assertIn(WARNING, " ".join((out + err).split()))


if __name__ == "__main__":
    unittest.main()
