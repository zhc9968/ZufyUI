"""Offline protocol, adapters, design subset and failure regression tests."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import time
import unittest
from unittest.mock import patch
import xml.etree.ElementTree as ET

from common import LIMIT, Fault, decode, digest, encode, read_file
from design import cpp, preview, serialize, validate
from inspector import Inspector, parse_tree
from native import DEFAULTS, DESIGNER
from workspace import Workspace, exclusive
from zufyui_mcp import HERE, DEBUG, Server

DOC = decode((HERE / "design.json").read_bytes())
INIT = {"protocolVersion": "2025-11-25", "clientInfo": {"name": "tests", "version": "1"},
        "capabilities": {}}


def request(method, params=None, ident=1):
    msg = {"jsonrpc": "2.0", "method": method}
    if ident is not None:
        msg["id"] = ident
    if params is not None:
        msg["params"] = params
    return encode(msg)


def call(name, **args):
    return request("tools/call", {"name": name, "arguments": args})


def start():
    return [request("initialize", INIT), request("notifications/initialized", ident=None)]


def run_stdio(lines, *argv):
    proc = subprocess.run([sys.executable, "-B", str(HERE / "zufyui_mcp.py"), *argv],
                          input=b"\n".join(lines) + b"\n", check=True, capture_output=True,
                          timeout=12)
    if proc.stderr:
        raise AssertionError(proc.stderr)
    return [decode(line) for line in proc.stdout.splitlines()]


class Local(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory(dir=HERE)
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.w = Workspace(self.root, True)
        self.s = Server(Inspector(HERE / "snapshot.json", None, 1), self.w)
        for line in start():
            self.s.respond(line)

    def rpc(self, name, **args):
        result = self.s.respond(call(name, **args))["result"]
        self.assertFalse(result["isError"], result)
        self.assertEqual(json.loads(result["content"][0]["text"]), result["structuredContent"])
        return result["structuredContent"]

    def failure(self, code, name, **args):
        res = self.s.respond(call(name, **args))["result"]
        self.assertTrue(res["isError"])
        self.assertEqual(res["structuredContent"]["code"], code)

    def create(self):
        p = self.rpc("design_write", expected="missing", document=DOC)
        return self.rpc("apply", token=p["token"], confirm=p["after"])


class Protocol(Local):
    def test_stdio_all_reads(self):
        replies = run_stdio(start() + [request("tools/list")] + [call(t) for t in DEBUG]
                            + [call("design_read"), call("design_preview"), call("design_export")])
        self.assertEqual(len(replies), 11)
        self.assertEqual(len(replies[1]["result"]["tools"]), 14)
        for reply in replies[2:]:
            self.assertFalse(reply["result"]["isError"], reply)

    def test_negotiation(self):
        for version, want in (("2025-06-18", "2025-06-18"), ("unknown", INIT["protocolVersion"])):
            reply = Server(None).respond(request("initialize", dict(INIT, protocolVersion=version)))
            self.assertEqual(reply["result"]["protocolVersion"], want)
        self.assertEqual(self.s.respond(start()[0])["error"]["code"], -32600)

    def test_sequence(self):
        s = Server(None)
        self.assertEqual(s.respond(call("tree"))["error"]["code"], -32002)
        self.assertEqual(s.respond(request("initialize", {}))["error"]["code"], -32602)
        s.respond(start()[0])
        self.assertEqual(s.respond(call("tree"))["error"]["code"], -32002)
        self.assertIsNone(s.respond(start()[1]))
        self.assertIn("result", s.respond(request("tools/list")))

    def test_malformed_and_recovery(self):
        bad = [b"[]", b"null", b'{"jsonrpc":"2.0","method":"ping","id":true}',
               b"{", b'{"x":0,"x":0}', b"NaN", b"1e999", b'"\xff"', b'"\\ud800"',
               b"[" * 2000 + b"]" * 2000, b"x" * (LIMIT + 50)]
        replies = run_stdio(bad + [request("ping", ident="ok")])
        self.assertEqual(len(replies), len(bad) + 1)
        for reply in replies[:-1]:
            self.assertIn(reply["error"]["code"], (-32600, -32700))
        self.assertEqual(replies[-1]["id"], "ok")
        self.assertEqual(replies[-1]["result"], {})

    def test_errors(self):
        self.assertEqual(self.s.respond(request("oops"))["error"]["code"], -32601)
        for msg in (call("missing"), call("inspect_elements", limit=True),
                    call("inspect_elements", offset=-1), call("tree", path="x"),
                    call("apply", token="1"), call("undo", receipt="../x", confirm="0"*64),
                    call("design_export", format="exe"), request("tools/list", []),
                    request("tools/call", {"arguments": None, "name": "tree"})):
            self.assertEqual(self.s.respond(msg)["error"]["code"], -32602)

    def test_notification_cannot_apply(self):
        p = self.rpc("dry_run", expected="missing", document=DOC)
        msg = decode(call("apply", token=p["token"], confirm=p["after"]))
        del msg["id"]
        self.assertIsNone(self.s.respond(encode(msg)))
        self.assertFalse(self.w.path.exists())

    def test_legacy(self):
        result = self.rpc("inspect_elements", query="保存", type="Button")
        self.assertEqual(result["inspect_elements"]["items"][0]["path"], [0, 0, 1])
        self.assertTrue(result["meta"]["synthetic"])
        self.assertEqual(self.rpc("frame_stats")["frame_stats"][0]["frameWallMs"], 2.03)
        self.assertEqual(self.rpc("inspect_elements", limit=1, offset=1)["inspect_elements"]["total"], 4)
        with self.assertRaises(Fault):
            parse_tree("Window hwnd=0x1\n    Label\tbad\tid\t1,2 3x4\n")

    def test_vnext(self):
        common = "OK\nschema=zufyui-inspection/1\nwindow.pid=123\ncommand="
        capture = {"inspection": {"25": common + "25\nframe.number=7\ntrace.valid=1\n"
                                  "damage.plannedPhysical.0=0,1,20,40\npaint.op.0=0|2|...\n",
                                  "26": common + "26\ncache.bytes=100\n"}}
        snap = self.root / "capture.json"
        snap.write_bytes(encode(capture))
        self.s.inspector.file = snap
        for name, key, value in (("cache", "cache.bytes", "100"), ("frame_stats", "frame.number", "7"),
                                 ("present_damage", "damage.plannedPhysical.0", "0,1,20,40"),
                                 ("paint_plan", "paint.op.0", "0|2|...")):
            self.assertEqual(self.rpc(name)[name][key], value)
        self.failure("unavailable", "tree")
        capture["inspection"]["25"] = common + "25\ntrace.valid=0\n"
        snap.write_bytes(encode(capture))
        self.failure("unavailable", "paint_plan")
        snap.write_bytes(b"bad")
        self.failure("invalid_data", "cache")

    def test_debugger_snapshot(self):
        cmd3 = "hwnd=0xAB frame=4 render=1.1ms"
        text = ("# ZufyUI 快照  2027-01-01 target=0xAB\n\n===== 帧统计 (cmd 3) =====\n" +
                cmd3 + "\n\n===== 元素树 (cmd 4) =====\nWindow hwnd=0xAB\n"
                "  Label\t测试\tlabel\t1,2 80x40\n\n===== 最近错误 (cmd 13) =====\nprivate\n")
        snap = self.root / "snap.txt"
        snap.write_bytes(text.encode("utf-16"))
        self.s.inspector.file = snap
        self.assertEqual(self.rpc("frame_stats")["frame_stats"][0]["frame"], 4)
        self.assertNotIn("private", str(self.rpc("tree")))
        self.failure("unavailable", "present_damage")
        text += ("\n===== 总览 (cmd 24) =====\nOK\nschema=zufyui-inspection/1\n"
                 "command=24\nwindow.title=a=b\nframe.number=42\ncache.bytes=12\n"
                 "\n===== 最后帧损伤 / PaintPlan (cmd 25) =====\nOK\n"
                 "schema=zufyui-inspection/1\ncommand=25\npaint.ops=1\ntrace.valid=1\n")
        snap.write_bytes(text.replace("\n", "\r\n").encode("utf-16"))
        self.assertEqual(self.rpc("cache")["cache"]["cache.bytes"], "12")
        self.assertEqual(self.rpc("paint_plan")["paint_plan"]["paint.ops"], "1")
        self.assertEqual(self.rpc("frame_stats")["frame_stats"]["window.title"], "a=b")

    def test_reference_bridge_and_stdio(self):
        args = ["--bridge", sys.executable, "-B", str(HERE / "file_bridge.py"),
                str(HERE / "snapshot.json")]
        response = run_stdio(start() + [call("inspect_elements", id="save")], *args)
        page = response[1]["result"]["structuredContent"]
        self.assertEqual(page["source"], "bridge")
        self.assertEqual(page["inspect_elements"]["total"], 1)

    def test_bridge(self):
        cmd = [sys.executable, "-B", "-c",
               "import json,sys; k=json.load(sys.stdin)['section']; print(json.dumps({k:{'bytes':7}}))"]
        self.s.inspector = Inspector(None, cmd, 5)
        self.assertEqual(self.rpc("cache")["cache"]["bytes"], 7)

    def test_bridge_failures(self):
        for script, error in (("print('x'*1100000)", "too_large"), ("raise SystemExit(2)", "bridge_exit"),
                              ("print('{}')", "unavailable"), ("print('oops')", "invalid_data")):
            self.s.inspector = Inspector(None, [sys.executable, "-B", "-c", script], 5)
            self.failure(error, "cache")

    def test_bridge_deadline_and_recovery(self):
        t = time.monotonic()
        replies = run_stdio(start() + [call("cache"), request("ping"), call("design_validate")],
                            "--timeout", "0.25", "--bridge", sys.executable, "-B", "-c",
                            "import time; time.sleep(15)")
        self.assertLess(time.monotonic() - t, 10)
        self.assertEqual(replies[1]["result"]["structuredContent"]["code"], "timeout")
        self.assertEqual(replies[2]["result"], {})
        self.assertFalse(replies[3]["result"]["isError"])


class Documents(Local):
    def test_roundtrip(self):
        self.assertEqual(self.rpc("design_validate", document=DOC)["nodes"], 3)
        self.assertEqual(json.loads(self.rpc("design_export", document=DOC)["content"]), DOC)
        self.assertTrue(self.rpc("design_preview", document=DOC)["approximate"])

    def test_community(self):
        doc = copy.deepcopy(DOC)
        doc["schema"] = "zufyui.ui.v1"
        doc["root"]["type"] = "RowBox"
        self.assertIn("ZufyUI::RowBox", cpp(doc))
        doc["root"]["type"] = "Row"
        self.failure("invalid_data", "design_validate", document=doc)

    def test_bad_nodes(self):
        for changes in ({"id": "main"}, {"id": "2abc"}, {"type": "Missing"},
                        {"props": {"width": True}}, {"props": {"text": "\0"}},
                        {"props": {"unknown": 1}}, {"action": "unsupported"}, {"children": [{}]}):
            doc = copy.deepcopy(DOC)
            doc["root"]["children"][0].update(changes)
            self.failure("invalid_data", "design_validate", document=doc)
        self.assertFalse(self.w.path.exists())

    def test_designer(self):
        leaf = dict(DEFAULTS, id="a", type="TextBox", text="中文 😀", children=[])
        root = dict(DEFAULTS, id="root", type="Column", children=[leaf])
        doc = dict(schema=DESIGNER, root=root, nextId=3)
        self.assertTrue(serialize(doc).isascii())
        self.assertEqual(decode(serialize(doc)), doc)
        self.w.path.write_bytes(serialize(doc))
        plan = self.rpc("dry_run", id="a", props={"text": "修改"}, expected=digest(serialize(doc)))
        self.assertEqual(plan["changed"], ["a"])
        self.rpc("apply", token=plan["token"], confirm=plan["after"])
        self.assertEqual(decode(self.w.path.read_bytes())["root"]["children"][0]["text"], "修改")
        self.failure("unsupported", "design_export", format="cpp")
        self.failure("invalid_data", "dry_run", id="a", props={"id": "b"}, expected=plan["after"])
        leaf["checked"] = 1
        self.failure("invalid_data", "design_validate", document=doc)

    def test_quotes_and_unicode(self):
        doc = copy.deepcopy(DOC)
        doc["root"]["children"][0]["props"]["text"] = '</text><script>雪😀"\\\n'
        svg = preview(doc)
        ET.fromstring(svg)
        self.assertNotIn("<script>", svg)
        self.assertNotIn("<script>", cpp(doc))
        self.assertIn(r"\xD83D\xDE00", cpp(doc))

    def test_size(self):
        doc = copy.deepcopy(DOC)
        doc["root"]["children"] = [dict(type="Label", id=f"x{i}") for i in range(512)]
        with self.assertRaises(Fault):
            validate(doc)
        self.w.path.write_bytes(b" " * (LIMIT + 1))
        self.failure("too_large", "design_read")


class Transactions(Local):
    def test_interactive_stdio_write_and_undo(self):
        import queue
        import threading
        with subprocess.Popen([sys.executable, "-B", str(HERE / "zufyui_mcp.py"),
                               "--workspace", str(self.root), "--allow-write"],
                              stdin=subprocess.PIPE, stdout=subprocess.PIPE) as proc:
            replies = queue.Queue()

            def reader():
                for line in proc.stdout:
                    replies.put(decode(line))

            thread = threading.Thread(target=reader, daemon=True)
            thread.start()

            def send(line, reply=True):
                proc.stdin.write(line + b"\n")
                proc.stdin.flush()
                if reply:
                    return replies.get(timeout=10)["result"]

            try:
                send(start()[0])
                send(start()[1], False)
                plan = send(call("design_write", document=DOC, expected="missing"))["structuredContent"]
                self.assertFalse(self.w.path.exists())
                receipt = send(call("apply", token=plan["token"], confirm=plan["after"]))["structuredContent"]
                self.assertEqual(read_file(self.w.path), serialize(DOC))
                response = send(call("undo", receipt=receipt["receipt"], confirm=receipt["sha256"]))
                self.assertTrue(response["structuredContent"]["undone"])
                self.assertFalse(self.w.path.exists())
            finally:
                proc.stdin.close()
                try:
                    proc.wait(timeout=5)
                except subprocess.TimeoutExpired:
                    proc.kill()
                    proc.wait(timeout=5)
                thread.join(timeout=2)
            self.assertEqual(proc.returncode, 0)

    def test_read_only(self):
        self.w.writable = False
        p = self.rpc("dry_run", expected="missing", document=DOC)
        self.failure("read_only", "apply", token=p["token"], confirm=p["after"])
        self.failure("read_only", "undo", receipt="0"*64, confirm="0"*64)
        self.assertEqual(list(self.root.iterdir()), [])

    def test_create_undo(self):
        self.assertEqual(self.rpc("design_read")["sha256"], "missing")
        r = self.create()
        self.assertEqual(self.w.path.read_bytes(), serialize(DOC))
        self.rpc("undo", receipt=r["receipt"], confirm=r["sha256"])
        self.assertFalse(self.w.path.exists())
        self.failure("not_found", "undo", receipt=r["receipt"], confirm=r["sha256"])

    def test_exact_undo_after_restart(self):
        raw = b"\xef\xbb\xbf" + json.dumps(DOC, indent=4).encode() + b"\r\n"
        self.w.path.write_bytes(raw)
        p = self.rpc("dry_run", id="save", props={"text": "new"}, expected=digest(raw))
        self.assertEqual(self.w.path.read_bytes(), raw)
        self.assertEqual(p["changed"], ["save"])
        r = self.rpc("apply", token=p["token"], confirm=p["after"])
        self.s.designs = Workspace(self.root, True)
        self.rpc("undo", receipt=r["receipt"], confirm=r["sha256"])
        self.assertEqual(self.w.path.read_bytes(), raw)

    def test_stale_apply(self):
        p = self.rpc("dry_run", expected="missing", document=DOC)
        self.w.path.write_bytes(b"edited")
        self.failure("stale", "apply", token=p["token"], confirm=p["after"])
        self.assertEqual(self.w.path.read_bytes(), b"edited")

    def test_stale_undo(self):
        r = self.create()
        self.w.path.write_bytes(b"changed")
        self.failure("stale", "undo", receipt=r["receipt"], confirm=r["sha256"])
        self.assertEqual(self.w.path.read_bytes(), b"changed")

    def test_expiration_and_replay(self):
        p = self.rpc("dry_run", expected="missing", document=DOC)
        self.failure("mismatch", "apply", token=p["token"], confirm="0"*64)
        self.failure("expired_plan", "apply", token=p["token"], confirm=p["after"])
        p = self.rpc("dry_run", expected="missing", document=DOC)
        with patch("workspace.time.monotonic", return_value=time.monotonic()+500):
            self.failure("expired_plan", "apply", token=p["token"], confirm=p["after"])

    def test_tamper(self):
        r = self.create()
        self.w.receipt_path(r["receipt"]).write_bytes(b"tampered")
        self.failure("bad_receipt", "undo", receipt=r["receipt"], confirm=r["sha256"])
        self.assertEqual(self.w.path.read_bytes(), serialize(DOC))

    def test_lock(self):
        p = self.rpc("dry_run", expected="missing", document=DOC)
        with exclusive(self.root / ".zufy.lock"):
            self.failure("busy", "apply", token=p["token"], confirm=p["after"])
        self.rpc("apply", token=p["token"], confirm=p["after"])

    def test_failed_rename_preserves_file(self):
        raw = json.dumps(DOC).encode()
        self.w.path.write_bytes(raw)
        p = self.rpc("dry_run", id="save", props={"text": "new"}, expected=digest(raw))
        with patch("workspace.os.replace", side_effect=OSError):
            self.failure("io_error", "apply", token=p["token"], confirm=p["after"])
        self.assertEqual(self.w.path.read_bytes(), raw)
        self.assertFalse(list(self.root.glob(".zufy-*")))

    def test_reject_directory(self):
        self.w.path.mkdir()
        self.failure("unsafe_path", "design_read")


if __name__ == "__main__":
    unittest.main()
