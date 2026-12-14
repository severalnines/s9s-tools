#!/usr/bin/env python3
"""Offline CLI tests. Use disposable keys and a TLS server on loopback only."""
import base64
import hashlib
import json
import os
import ssl
import subprocess
import sys
import tempfile
import threading
import unittest
from http.server import BaseHTTPRequestHandler, HTTPServer
from pathlib import Path

BINARY = Path(__file__).resolve().parents[1] / "s9s" / "s9s"
SECRET = ' test"secret\\value '
LOGIN = "fixture-controller-secret"
BASE = dict(request_status="Ok", vendor="elasticsearch", security_state="enabled")
USER = dict(name="reader", roles=["orders"], role_grants=[
    dict(role="orders", sources=[dict(type="direct")])])
GROUP = dict(patterns=["orders-*"], privileges=["read"])
ROLE = dict(name="orders", revision="rev1", cluster_permissions=["monitor"],
            index_permissions=[dict(GROUP, has_field_or_document_security=False,
                                    allow_restricted_indices=False)],
            mapped_by=[], is_built_in=False, sections_not_shown=[])
CAPABILITIES = dict(verified_security_writes=True)
CATALOG = dict(BASE, capabilities=CAPABILITIES, index_permissions=["read"], cluster_permissions=[])
ROLES = dict(BASE, capabilities=CAPABILITIES, roles=[ROLE], total=1, role_mappings_state="enabled",
             role_mappings_with_role_templates=[])


class Rpc(BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass

    def do_POST(self):
        body = json.loads(self.rfile.read(int(self.headers["Content-Length"])))
        self.server.calls.append((self.path, body, self.headers.get("Cookie")))
        if self.path == "/v2/auth":
            data = {"request_status": "Ok", "request_id": body["request_id"]}
            if body["operation"] == "authenticate":
                data["challenge"] = self.server.challenge
            elif body["operation"] == "authenticateResponse":
                self.server.signature.write_bytes(base64.b64decode(body["signature"]))
                verified = subprocess.run(
                    ["openssl", "dgst", "-sha256", "-verify", self.server.public,
                     "-signature", self.server.signature],
                    input=self.server.challenge.encode(), capture_output=True)
                if (verified.returncode or self.headers.get("Cookie") != "session=" + LOGIN
                        or self.server.reject_login):
                    data["request_status"] = "AccessDenied"
            else:
                data["request_status"] = "InvalidRequest"
        elif not self.server.answers:
            return
        else:
            data = self.server.answers.pop(0)
        if isinstance(data, bytes):
            self.connection.sendall(data)
            return
        if not data.get("omit_id", False):
            data = dict({"request_id": body["request_id"]}, **data)
        else:
            data = {k: v for k, v in data.items() if k != "omit_id"}
        raw = json.dumps(data).encode()
        self.send_response(200)
        self.send_header("Content-Length", str(len(raw)))
        self.send_header("Set-Cookie", "session=" + LOGIN)
        self.end_headers()
        self.wfile.write(raw)


class Elastic(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        work = tempfile.TemporaryDirectory()
        cls.addClassCleanup(work.cleanup)
        cls.home = Path(work.name)
        key, cert = cls.home / "key", cls.home / "cert"
        subprocess.run(["openssl", "req", "-x509", "-nodes", "-newkey", "rsa:2048",
                        "-subj", "/CN=localhost", "-keyout", key, "-out", cert],
                       check=True, stderr=subprocess.DEVNULL)
        pin = hashlib.sha256(ssl.PEM_cert_to_DER_cert(cert.read_text())).hexdigest()
        ctx = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
        ctx.load_cert_chain(cert, key)
        server = cls.server = HTTPServer(("127.0.0.1", 0), Rpc)
        cls.key = key
        key.chmod(0o600)
        server.signature, server.public = cls.home / "sig", cls.home / "pub"
        subprocess.run(["openssl", "pkey", "-in", key, "-pubout", "-out", server.public],
                       check=True)
        # Rotate the leaf after successful authentication to exercise the
        # pre-transmission failure on the next connection, not a login failure.
        other = cls.home / "other"
        subprocess.run(["openssl", "req", "-x509", "-key", key, "-subj", "/CN=other",
                        "-out", other], check=True, stderr=subprocess.DEVNULL)
        replacement = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
        replacement.load_cert_chain(other, key)

        def select_cert(sock, hostname, original):
            if server.change_pin and len(server.calls) >= 3:
                sock.context = replacement

        ctx.set_servername_callback(select_cert)
        server.socket = ctx.wrap_socket(server.socket, server_side=True)
        worker = threading.Thread(target=server.serve_forever, daemon=True)
        worker.start()
        cls.addClassCleanup(server.server_close)
        cls.addClassCleanup(server.shutdown)
        cls.common = ["--cluster-id=8", "--user=admin", "--key-file=" + str(key),
                      f"--controller=https://127.0.0.1:{server.server_port}",
                      "--controller-cert-sha256=" + pin]
        cls.dumps = cls.home / "debug"
        cls.dumps.mkdir()

    def cli(self, args, answers=(), code=0, stdin=b"", human=False, common=None,
            change_pin=False, reject_login=False, gate=None):
        reads = ("--list-users", "--list-roles", "--list-privileges")
        edit = "--update-role" in args
        create_user = "--create-user" in args
        create_role = "--create-role" in args
        write = not any(action in args for action in reads)
        responses = list(answers)
        if gate is not None:
            self.assertTrue(write)
            self.assertFalse(responses)
            responses = [gate]
        elif write and not edit:
            if create_user:
                responses.insert(0, dict(BASE, capabilities=CAPABILITIES, total=1,
                                         role_mappings_state="not_applicable",
                                         users=[dict(USER, name="reader_extra")]))
            elif create_role:
                responses.insert(0, dict(ROLES, roles=[dict(ROLE, name="orders2")]))
            else:
                responses.insert(0, CATALOG)
        self.server.calls, self.server.answers = [], responses
        self.server.challenge = os.urandom(20).hex()
        self.server.change_pin, self.server.reject_login = change_pin, reject_login
        env = dict(os.environ, HOME=str(self.home), CMON_CLUSTER_ID="99",
                   CMON_CONTROLLER="http://127.0.0.1:1/untrusted",
                   S9S_VERBOSE="1", S9S_DEBUG_PRINT_REQUEST="1",
                   S9S_DEBUG_SAVE_REQUEST_EXAMPLES=str(self.dumps))
        argv = [BINARY, "elastic", *(self.common if common is None else common),
                *args, *([] if human else ["--json"])]
        proc = subprocess.run(argv, input=stdin, capture_output=True, timeout=10, env=env)
        output = proc.stdout.decode()
        for secret in (LOGIN, "test", "secret", "PRIVATE KEY"):
            self.assertNotIn(secret, output + proc.stderr.decode())
        self.assertEqual(list(self.dumps.iterdir()), [])
        self.assertEqual(proc.returncode, code, (output, proc.stderr))
        calls = self.server.calls
        if not calls:
            self.assertIn(code, [3, 6])
            return json.loads(output) if output else None
        self.assertEqual(calls[0][1]["username"], "admin")
        self.assertEqual(calls[1][1]["operation"], "authenticateResponse")
        self.assertTrue(calls[1][1]["signature"])
        self.assertNotIn(calls[1][1]["signature"], output + proc.stderr.decode())
        self.assertEqual(calls[1][2], "session=" + LOGIN)
        if reject_login:
            self.assertEqual(len(calls), 2)
            return json.loads(output)
        if write:
            probe = calls[2][1]
            operation = "getElasticSecurityCatalog"
            if edit or create_role:
                operation = "getElasticSecurityRoles"
            elif create_user:
                operation = "getElasticSecurityUsers"
            self.assertEqual(probe["operation"], operation)
            self.assertEqual(set(probe), {"operation", "cluster_id", "request_created", "request_id"})
        for path, body, cookie in calls[2:]:
            self.assertEqual(path, "/v2/clusters/")
            self.assertEqual(cookie, "session=" + LOGIN)
            self.assertEqual(body["cluster_id"], 8)
        self.assertFalse(self.server.answers)
        expected = 1 if gate is not None or change_pin else max(1, len(answers)) + int(write and not edit)
        self.assertEqual(len(calls), 2 + expected)
        if human:
            return output
        result = json.loads(output)
        self.assertEqual(result["exit_code"], code)
        return result

    def test_inventory(self):
        user = dict(USER, role_grants=USER["role_grants"] + [
            dict(role="mapped", sources=[dict(type="mapping", mapping="ldap")])])
        users = dict(BASE, vendor="opensearch", role_mappings_state="enabled",
                     users=[user, dict(USER, name="other")], total=2)
        args = ["--list-users", "--name=reader"]
        result = self.cli(args, [users])
        self.assertEqual(self.server.calls[-1][1]["operation"], "getElasticSecurityUsers")
        self.assertNotIn("name", self.server.calls[-1][1])
        self.assertEqual(result["users"], [user])
        self.assertIn("Hidden", result["visibility"])
        output = self.cli(args, [users], human=True)
        for label in ("direct roles", "mapping", "ldap"):
            self.assertIn(label, output)
        self.assertNotIn("other", output)
        unicode_user = dict(USER, name="élève🎨")
        self.assertEqual(self.cli(["--list-users"], [dict(users, total=1, users=[unicode_user])])
                         ["users"][0]["name"], unicode_user["name"])
        self.cli(["--list-users", "--name=missing"], [users], 4)
        for partial in (dict(users, role_mappings_state="unreachable"),
                        dict(users, users={}), dict(users, total=5),
                        dict(users, users=[dict(USER, role_grants=[])], total=1),
                        dict(users, security_state="disabled")):
            self.assertTrue(self.cli(args, [partial], 8)["incomplete"])
        templates = dict(ROLES, role_mappings_with_role_templates=["dynamic"])
        result = self.cli(["--list-roles", "--name=orders"], [templates])
        self.assertEqual(result["roles"][0]["revision"], "rev1")
        self.assertIn("template_warning", result)
        self.assertIn("dynamic", self.cli(["--list-roles"], [templates], human=True))
        catalog = dict(BASE, index_permissions=["read", "write"], cluster_permissions=[])
        result = self.cli(["--list-privileges", "--name=read"], [catalog])
        self.assertEqual(result["index_permissions"], ["read"])
        self.assertEqual(self.server.calls[-1][1]["operation"], "getElasticSecurityCatalog")

    def test_users(self):
        create = ["--create-user", "--name=reader", "--roles=orders", "--password-stdin"]
        data = (SECRET + "\n").encode()
        self.cli(create, [dict(BASE, user=USER, engine_reason=SECRET)], stdin=data)
        sent = self.server.calls[-1][1]
        self.assertEqual(sent["operation"], "createElasticSecurityUser")
        self.assertEqual(sent["password"], SECRET)
        self.assertEqual(sent["roles"], ["orders"])
        self.assertNotIn("allow_unencrypted", sent)
        for result in (dict(BASE, user=dict(USER, name="someone")),
                       dict(BASE, user=dict(USER, roles=[])),
                       dict(BASE, user_replaced=True, user=USER), BASE,
                       dict(BASE, request_status="TryAgain", user_replaced=True),
                       dict(BASE, request_status="UnknownError", error_string=SECRET)):
            self.cli(create, [result], 7, data)
        reset = ["--reset-password", "--name=reader", "--password-stdin"]
        self.cli(reset, [dict(BASE, vendor="opensearch", password_changed=True)], stdin=data)
        self.assertEqual(self.server.calls[-1][1]["operation"], "resetElasticSecurityUserPassword")
        self.cli(reset, [dict(BASE, password_changed="true")], 7, data)
        change = ["--change-roles", "--name=reader", "--roles=", "--expected-roles=orders"]
        self.cli(change, [dict(BASE, user=dict(USER, roles=[], role_grants=[]))])
        sent = self.server.calls[-1][1]
        self.assertEqual(sent["operation"], "changeElasticSecurityUserRoles")
        self.assertEqual(sent["expected_roles"], ["orders"])
        self.assertEqual(sent["roles"], [])
        self.assertTrue(set(sent).isdisjoint(["backend_roles", "attributes", "role_grants"]))
        self.cli(["--change-roles", "--name=reader", "--roles=orders", "--expected-roles="],
                 [dict(BASE, user=USER)])
        self.assertEqual(self.server.calls[-1][1]["expected_roles"], [])
        self.cli(change, [dict(BASE, request_status="TryAgain", current_roles=[])], 7)
        for state in (True, False):
            args = ["--enable-user" if state else "--disable-user", "--name=reader"]
            self.cli(args, [dict(BASE, user_enabled=state)])
            self.assertIs(self.server.calls[-1][1]["enabled"], state)
            self.assertEqual(self.server.calls[-1][1]["operation"], "setElasticSecurityUserEnabled")
            self.cli(args, [dict(BASE, user_enabled=not state)], 7)
        delete = ["--delete-user", "--name=reader"]
        self.cli(delete, [dict(BASE, user_deleted=True, api_keys_invalidated=1)])
        self.assertEqual(self.server.calls[-1][1]["operation"], "deleteElasticSecurityUser")
        partial = dict(BASE, request_status="UnknownError", api_keys_invalidated=2)
        self.assertEqual(self.cli(delete, [partial], 7)["api_keys_invalidated"], 2)
        self.assertIn("api_keys_invalidated: 2", self.cli(delete, [partial], 7, human=True))
        self.cli(delete, [dict(BASE, request_status="AccessDenied")], 3)

    def test_create_requires_clear_inventory(self):
        user = ["--create-user", "--name=reader", "--roles=orders", "--password-stdin"]
        role = ["--create-role", "--name=orders", "--index=orders-*:read"]
        for vendor in ("elasticsearch", "opensearch"):
            users = dict(BASE, vendor=vendor, capabilities=CAPABILITIES, total=1,
                         role_mappings_state="enabled", users=[USER])
            roles = dict(ROLES, vendor=vendor)
            for action, present, collection, stdin in (
                    (user, users, "users", (SECRET + "\n").encode()),
                    (role, roles, "roles", b"")):
                with self.subTest(vendor=vendor, collection=collection):
                    result = self.cli(action, gate=present, code=2, stdin=stdin)
                    self.assertEqual(result["refusal"], "name_exists")
                    self.assertNotIn(collection, result)
                for malformed in (dict(present, **{collection: []}),
                                  dict(present, **{collection: [{}]}),
                                  dict(present, role_mappings_state="unreachable")):
                    with self.subTest(vendor=vendor, collection=collection, incomplete=True):
                        self.cli(action, gate=malformed, code=8, stdin=stdin)
                for status, code in (("ObjectNotFound", 4), ("AccessDenied", 3), ("TryAgain", 2)):
                    with self.subTest(status=status):
                        self.cli(action, gate=dict(present, request_status=status), code=code, stdin=stdin)

    def test_unknown_deletion(self):
        args = ["--delete-user", "--name=reader"]
        for status in ("TryAgain", "UnknownError"):
            reply = dict(BASE, request_status=status, user_deleted=False, api_keys_invalidated=2)
            with self.subTest(status=status):
                result = self.cli(args, [reply], 7)
                self.assertNotIn("user_deleted", result)
                self.assertEqual(result["api_keys_invalidated"], 2)
                self.assertNotIn("user_deleted", self.cli(args, [reply], 7, human=True))
        verified = self.cli(args, [dict(BASE, user_deleted=True)])
        self.assertIs(verified["user_deleted"], True)

    def test_wrong_direct_role_types(self):
        args = ["--change-roles", "--name=reader", "--roles=123", "--expected-roles="]
        for roles in ([123], [], ["123", 123], ["123", None]):
            with self.subTest(roles=roles):
                self.cli(args, [dict(BASE, user=dict(USER, roles=roles))], 7)
        self.cli(args, [dict(BASE, user=dict(USER, roles=["123"]))], 7)
        direct = dict(role="123", sources=[dict(type="direct")])
        matching = dict(USER, roles=["123"], role_grants=[direct])
        self.cli(args, [dict(BASE, user=matching)])
        mapped = dict(role="orders", sources=[dict(type="mapping", mapping="ldap")])
        self.cli(args, [dict(BASE, vendor="opensearch",
                             user=dict(matching, role_grants=[mapped, direct]))])

    def test_json_controls(self):
        ignored = dict(BASE, password_changed=True, engine_reason="\b\f")
        args = ["--reset-password", "--name=reader", "--password-stdin"]
        result = self.cli(args, [ignored], stdin=(SECRET + "\n").encode())
        self.assertNotIn("engine_reason", result)
        value = "before\bmiddle\fafter\u001b[0m"
        record = dict(USER, full_name=value)
        reply = dict(BASE, role_mappings_state="not_applicable", total=1, users=[record])
        for raw in (reply, self.unicode_controls(reply)):
            with self.subTest(escaped=isinstance(raw, bytes)):
                listed = self.cli(["--list-users"], [raw])
                self.assertEqual(listed["users"][0]["full_name"], value)
                human = self.cli(["--list-users"], [raw], human=True)
                self.assertIn(r"before\bmiddle\fafter\u001b[0m", human)
                self.assertFalse(any(c in human for c in ("\b", "\f", "\x1b")))

    @staticmethod
    def unicode_controls(reply):
        body = json.dumps(dict(reply, request_id=3)).replace(r"\b", r"\u0008")
        data = body.replace(r"\f", r"\u000c").encode()
        return f"HTTP/1.1 200 OK\r\nContent-Length: {len(data)}\r\n\r\n".encode() + data

    def test_unknown_role_deletion(self):
        args = ["--delete-role", "--name=orders"]
        for status in ("UnknownError", "TryAgain"):
            with self.subTest(status=status):
                reply = dict(BASE, request_status=status, role_deleted=False)
                self.assertNotIn("role_deleted", self.cli(args, [reply], 7))
                self.assertNotIn("role_deleted", self.cli(args, [reply], 7, human=True))
        self.assertIs(self.cli(args, [dict(BASE, role_deleted=True)])["role_deleted"], True)

    def test_role_changes(self):
        args = ["--name=orders", "--index=orders-*:read", "--cluster-permissions=monitor"]
        saved = dict(BASE, role=ROLE)
        self.cli(["--create-role", *args], [saved])
        sent = self.server.calls[-1][1]
        self.assertEqual(sent["operation"], "createElasticSecurityRole")
        self.assertEqual(sent["index_permissions"], [GROUP])
        groups = ROLE["index_permissions"] + [dict(GROUP, patterns=["books-*", "shelf-*"],
                                                   has_field_or_document_security=False)]
        self.cli(["--create-role", *args, "--index=books-*,shelf-*:read"],
                 [dict(BASE, role=dict(ROLE, index_permissions=groups))])
        self.assertEqual(len(self.server.calls[-1][1]["index_permissions"]), 2)
        edit = ["--update-role", *args, "--revision=rev1"]
        self.cli(edit, [ROLES, saved])
        self.assertEqual(self.server.calls[-2][1]["operation"], "getElasticSecurityRoles")
        self.assertEqual(self.server.calls[-1][1]["operation"], "updateElasticSecurityRole")
        self.assertEqual(self.server.calls[-1][1]["revision"], "rev1")
        self.cli(edit, [ROLES, dict(saved, role=dict(ROLE, cluster_permissions=[]))], 7)
        self.cli(edit, [dict(ROLES, roles=[dict(ROLE, revision="rev2")])], 2)
        self.cli(edit, [ROLES, dict(BASE, request_status="TryAgain", refusal="changed")], 2)
        for protected in (dict(ROLE, index_permissions=[dict(GROUP, has_field_or_document_security=True)]),
                          dict(ROLE, is_built_in=True), dict(ROLE, update_protection="value_not_exact")):
            self.cli(edit, [dict(ROLES, roles=[protected])], 3)
        delete = ["--delete-role", "--name=orders"]
        self.cli(delete, [dict(BASE, role_deleted=True)])
        self.assertEqual(self.server.calls[-1][1]["operation"], "deleteElasticSecurityRole")
        self.cli(delete, [dict(BASE, request_status="InvalidRequest", refusal="role_in_use")], 2)
        self.cli(delete, [dict(BASE, request_status="TryAgain", refusal="write_in_progress")], 2)
        self.cli(delete, [dict(BASE, role_deleted=False)], 7)
        self.cli(delete, [dict(BASE, role_deleted=True, request_id=42)], 7)
        self.cli(delete, [dict(BASE, role_deleted=True, password_changed=True)], 7)

    def test_identity_and_revision_types(self):
        role = ["--name=orders", "--index=orders-*:read", "--cluster-permissions=monitor"]
        for identity in ({}, {"name": None}, {"name": 123}):
            with self.subTest(identity=identity):
                user = dict(identity, roles=["orders"])
                self.cli(["--change-roles", "--name=reader", "--roles=orders",
                          "--expected-roles="], [dict(BASE, user=user)], 7)
            with self.subTest(role=identity):
                record = {k: v for k, v in ROLE.items() if k != "name"}
                self.cli(["--create-role", *role], [dict(BASE, role=dict(record, **identity))], 7)
        for revision in ({}, {"revision": None}, {"revision": 7}, {"revision": ""}):
            with self.subTest(revision=revision):
                record = {k: v for k, v in ROLE.items() if k != "revision"}
                self.cli(["--update-role", *role, "--revision=rev1"],
                         [dict(ROLES, roles=[dict(record, **revision)])], 2)

    def test_set_equivalence(self):
        args = ["--create-role", "--name=orders", "--index=orders-*:read",
                "--index=ledger-*:write", "--cluster-permissions=monitor"]
        first = ROLE["index_permissions"][0]
        second = dict(first, patterns=["ledger-*"], privileges=["write"])
        for groups in ([second, first], [first, second, first],
                       [dict(first, privileges=["read", "read"]), second]):
            with self.subTest(groups=groups):
                self.cli(args, [dict(BASE, role=dict(ROLE, index_permissions=groups))])
        swapped = [dict(first, privileges=["write"]), dict(second, privileges=["read"])]
        self.cli(args, [dict(BASE, role=dict(ROLE, index_permissions=swapped))], 7)
        self.cli(["--list-users"], [dict(BASE, total=1, role_mappings_state="not_applicable",
                                         users=[dict(USER, roles=["orders", "orders"])])])

    def test_typed_inventory(self):
        user = dict(USER, password_hash=SECRET, attributes={"credential": LOGIN},
                    role_grants=[dict(role="orders", password=LOGIN,
                                      sources=[dict(type="direct", password=SECRET)])])
        users = dict(BASE, role_mappings_state="not_applicable", total=1, users=[user],
                     capabilities=dict(unexpected=LOGIN, role_writes=dict(password=SECRET, create=True)))
        for human in (False, True):
            with self.subTest(human=human):
                result = self.cli(["--list-users"], [users], human=human)
                if not human:
                    self.assertEqual(result["users"], [USER])
                    self.assertEqual(result["capabilities"], {"role_writes": {"create": True}})
        active = dict(mapping="ldap", enabled=True, is_built_in=False, rule="username is app",
                      users=[], backend_roles=[], and_backend_roles=[], hosts=[])
        disabled = dict(active, mapping="disabled", enabled=False)
        args = ["--list-roles", "--name=orders"]
        entry = dict(ROLE, mapped_by=[dict(active, token=LOGIN), disabled], secret=SECRET,
                     index_permissions=[dict(ROLE["index_permissions"][0], password=SECRET)])
        result = self.cli(args, [dict(ROLES, roles=[entry])])
        self.assertEqual(result["roles"][0]["mapped_by"], [active, disabled])
        self.assertEqual(result["roles"][0]["index_permissions"], ROLE["index_permissions"])
        self.cli(args, [dict(ROLES, roles=[entry])], human=True)
        self.cli(args, [dict(ROLES, role_mappings_with_role_templates=[{"secret": LOGIN}])], 8)

    def test_filter_preserves_incomplete_status(self):
        malformed = dict(BASE, role_mappings_state="not_applicable", total=1,
                         users=[dict(USER, enabled="yes")])
        for extra in ([], ["--name=missing"]):
            with self.subTest(extra=extra):
                result = self.cli(["--list-users", *extra], [malformed], 8)
                self.assertTrue(result["incomplete"])

    def test_blank_rule(self):
        mapping = dict(mapping="orders", enabled=True, is_built_in=False,
                       rule="", users=[], backend_roles=[], and_backend_roles=[], hosts=[])
        args = ["--list-roles", "--name=orders"]
        for rule in ("", "  ", "\t\n\r"):
            with self.subTest(rule=rule):
                role = dict(ROLE, mapped_by=[dict(mapping, rule=rule)])
                self.cli(args, [dict(ROLES, roles=[role])], 8)
        disabled = dict(ROLE, mapped_by=[dict(mapping, enabled=False)])
        self.cli(args, [dict(ROLES, roles=[disabled])])
        self.cli(args, [dict(ROLES, vendor="opensearch", roles=[dict(ROLE, mapped_by=[mapping])])])

    @unittest.skipUnless(sys.platform == "darwin", "requires Darwin extended ACLs")
    def test_private_key_acl(self):
        # The fixture key is disposable, under a mode-0700 temporary directory.
        args = ["--delete-user", "--name=reader"]
        try:
            subprocess.run(["/bin/chmod", "+a", "everyone allow read", self.key], check=True)
            self.assertEqual(self.key.stat().st_mode & 0o777, 0o600)
            result = self.cli(args, code=3)
            self.assertEqual(result["refusal"], "invalid_private_key")
            self.assertFalse(self.server.calls)
        finally:
            subprocess.run(["/bin/chmod", "-N", self.key], check=True)
        self.cli(args, [dict(BASE, user_deleted=True)])

    def test_completion(self):
        def complete(*words):
            script = 'source "$1"; shift; COMP_WORDS=(s9s "$@"); COMP_CWORD=$#; _s9s; echo "${COMPREPLY[@]}"'
            result = subprocess.run(["bash", "-c", script, "bash",
                                     BINARY.parents[1] / "doc" / "s9s_completion", *words],
                                    check=True, capture_output=True, text=True)
            return result.stdout.split()
        self.assertIn("elastic", complete("ela"))
        self.assertIn("--list-roles", complete("elastic", ""))
        self.assertEqual(complete("elastic", "--create-user", "--pass"), ["--password-stdin"])
        self.assertIn("--controller-cert-sha256=", complete("elastic", "--list-users", "--cont"))
        self.assertIn("--revision=", complete("elastic", "--update-role", "--rev"))
        self.assertNotIn("--password-stdin", complete("elastic", "--delete-user", ""))

    def test_mapping_fields(self):
        for vendor in ("elasticsearch", "opensearch"):
            mapping = dict(mapping="orders", enabled=True, is_built_in=False,
                           rule="username is app" if vendor == "elasticsearch" else "",
                           users=["app"] if vendor == "opensearch" else [], backend_roles=[],
                           and_backend_roles=[], hosts=[])
            args = ["--list-roles", "--name=orders"]
            self.cli(args, [dict(ROLES, vendor=vendor, roles=[dict(ROLE, mapped_by=[mapping])])])
            for item in ({"mapping": "orders"}, dict(mapping, enabled=1),
                         dict(mapping, rule=None), dict(mapping, hosts=[LOGIN, {}])):
                with self.subTest(vendor=vendor, mapping=list(item.keys())):
                    record = dict(ROLE, mapped_by=[item])
                    self.cli(args, [dict(ROLES, vendor=vendor, roles=[record])], 8)

    def test_request_id(self):
        for bad in (dict(omit_id=True), dict(request_id=None), dict(request_id="4"),
                    dict(request_id=4.0), dict(request_id=False)):
            with self.subTest(bad=bad):
                self.cli(["--delete-user", "--name=reader"], [dict(BASE, user_deleted=True, **bad)], 7)

    def test_missing_cluster(self):
        for action in (["--list-users"], ["--delete-user", "--name=reader"]):
            with self.subTest(action=action):
                result = self.cli(action, [{"request_status": "ClusterNotFound"}], 4)
                self.assertEqual(result["request_status"], "ClusterNotFound")

    def test_key_and_login(self):
        args = ["--delete-user", "--name=reader"]
        self.cli(args, code=3, reject_login=True)
        with self.subTest(change_pin=True):
            self.cli(args, code=5, change_pin=True)
        try:
            for mode in (0o640, 0o604, 0o644):
                with self.subTest(mode=mode):
                    self.key.chmod(mode)
                    result = self.cli(args, code=3)
                    self.assertEqual(result["refusal"], "invalid_private_key")
                    self.assertFalse(self.server.calls)
        finally:
            self.key.chmod(0o600)
        alias = self.home / "linked"
        alias.symlink_to(self.key)
        self.cli(args, code=3, common=self.common[:2] + ["--key-file=" + str(alias)] + self.common[3:])
        self.assertFalse(self.server.calls)
        self.cli(args, [dict(BASE, user_deleted=True)])

    def test_controller_capability(self):
        args = ["--delete-user", "--name=reader"]
        for vendor in ("opensearch", "elasticsearch"):
            legacy = dict(BASE, vendor=vendor, index_permissions=["read"], cluster_permissions=[])
            # Reading an old controller must not be gated.
            self.cli(["--list-privileges"], [legacy])
            for caps in ({}, {"verified_security_writes": False}, {"verified_security_writes": 1},
                         {"verified_security_writes": "true"}, {"verified_security_writes": None}):
                with self.subTest(vendor=vendor, capabilities=caps):
                    result = self.cli(args, gate=dict(legacy, capabilities=caps), code=2)
                    self.assertEqual(result["refusal"], "verified_writes_required")
            self.cli(args, gate=legacy, code=2)
            self.cli(["--create-user", "--name=reader", "--roles=orders", "--password-stdin"],
                     gate=legacy, code=2, stdin=(SECRET + "\n").encode())
            self.cli(["--update-role", "--name=orders", "--index=orders-*:read",
                      "--cluster-permissions=monitor", "--revision=rev1"],
                     gate=dict(ROLES, vendor=vendor, capabilities={}), code=2)
            current = dict(CATALOG, vendor=vendor)
            self.assertIs(self.cli(["--list-privileges"], [current])
                          ["capabilities"]["verified_security_writes"], True)
        self.cli(args, gate=dict(CATALOG, request_status="AccessDenied"), code=3)
        self.cli(args, gate=dict(CATALOG, request_status="ClusterNotFound"), code=4)
        self.cli(args, gate=dict(CATALOG, omit_id=True), code=5)
        self.cli(args, gate=dict(CATALOG, request_id=44), code=5)
        self.cli(args, gate=dict(CATALOG, vendor="other"), code=8)
        self.cli(args, gate=dict(CATALOG, security_state="disabled"), code=8)

    def test_fail_closed(self):
        args = ["--delete-user", "--name=reader"]
        self.cli(args, code=3, common=self.common[:-1]+["--controller-cert-sha256=" + "0"*64])
        self.assertFalse(self.server.calls)
        for other in (["--force"], ["--cluster-id=3"], ["--delete-role"], ["--verbose"],
                      ["--name=extra"], ["--password=" + LOGIN], ["--index=x:y"], ["--json"]):
            self.cli(args+other, code=6)
            self.assertFalse(self.server.calls)
        self.cli(args, code=6, common=self.common[1:])
        self.cli(["--change-roles", "--name=x", "--roles="], code=6)
        self.cli(["--update-role", "--name=x", "--index=x:y", "--revision=r"], code=6)
        for data in (b"", b"\n", b"no-newline", b"\xff\n", b"line\nextra", b"x\0y\n", b"x"*4097+b"\n"):
            self.cli(["--reset-password", "--name=reader", "--password-stdin"], code=6, stdin=data)
            self.assertFalse(self.server.calls)
        self.cli(args, [], 7)
        self.cli(args, [dict(BASE, request_status="Redirect")], 7)
        body = json.dumps(dict(BASE, user_deleted=True, request_id=4)).encode()
        for status, length, raw in ((500, len(body), body), (200, len(body)+1, body),
                                    (200, len(body), body[:-1]+b"?"),
                                    (200, len(body)+20, body[:-1]+b',"user_deleted":true}')):
            reply = f"HTTP/1.1 {status} X\r\nContent-Length: {length}\r\n\r\n".encode()+raw
            self.cli(args, [reply], 7)


if __name__ == "__main__":
    unittest.main()
