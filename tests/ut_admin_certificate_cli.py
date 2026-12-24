#!/usr/bin/env python3
"""Offline administrator certificate actions on the pinned elastic transport."""
import json
import os
import subprocess
import unittest

from ut_elastic_cli import BINARY
import ut_elastic_cli

VENDOR = "--vendor=opensearch"
ENABLE = "--admin-cert=enable"
CHECK = "--admin-cert=check"
RENEW = "--admin-cert=renew"
REMOVE = "--admin-cert=remove"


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
                              env=dict(os.environ, HOME=str(self.home)),
                              capture_output=True, text=True, timeout=10)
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


if __name__ == "__main__":
    unittest.main()
