"""Bounded in-memory plans, cooperative locking and byte-exact disk receipts."""
import base64
from contextlib import contextmanager
from dataclasses import dataclass
import os
from pathlib import Path
import secrets
import tempfile
import time

from common import Fault, check_file, decode, digest, encode, read_file, require
from native import DEFAULTS, DESIGNER
from design import MAX_DESIGN, cpp, preview, serialize, validate


def parse_document(raw):
    if raw is None:
        return None
    try:
        obj = decode(raw)
    except (ValueError, RecursionError, OverflowError):
        raise Fault("invalid_data", "Malformed design file") from None
    validate(obj)
    return obj


@contextmanager
def exclusive(path):
    check_file(path)
    # Cooperative cross-process lock. Owned by the OS and released on close.
    with path.open("a+b") as lock:
        lock.seek(0)
        try:
            if os.name == "nt":
                import msvcrt
                msvcrt.locking(lock.fileno(), msvcrt.LK_NBLCK, 1)
            else:
                import fcntl
                fcntl.flock(lock.fileno(), fcntl.LOCK_EX | fcntl.LOCK_NB)
        except OSError:
            raise Fault("busy", "Workspace locked") from None
        yield


def replace_file(path, raw):
    check_file(path)
    if raw is None:
        path.unlink()
        return
    fd, tmp = tempfile.mkstemp(prefix=".zufy-", dir=path.parent)
    try:
        with os.fdopen(fd, "wb") as out:
            out.write(raw)
            out.flush()
            os.fsync(out.fileno())
        os.replace(tmp, path)
    finally:
        Path(tmp).unlink(missing_ok=True)


@dataclass(frozen=True)
class Plan:
    expires: float
    before: str
    payload: bytes


class Workspace:
    def __init__(self, root, writable=False):
        self.root = root.resolve(strict=True)
        self.path = self.root / "design.json"
        self.writable = writable
        self.plans = {}

    def read(self):
        require(self.root.resolve(strict=True) == self.root, "Workspace moved", "unsafe_path")
        return read_file(self.path, MAX_DESIGN, optional=True)

    def stage(self, raw, doc, expected):
        require(digest(raw) == expected, "Reload current design", "stale")
        old = parse_document(raw)
        payload = serialize(doc)
        require(raw != payload, "No byte changes", "unchanged")
        before = validate(old) if old else {}
        after = validate(doc)
        # Exclude descendant edits from the parent's local diff.
        def local(node):
            return ({k: v for k, v in node.items() if k != "children"},
                    [n["id"] for n in node.get("children", [])])
        now = time.monotonic()
        self.plans = {k: v for k, v in self.plans.items() if v.expires > now}
        if len(self.plans) >= 16:
            self.plans.pop(next(iter(self.plans)))
        token = secrets.token_hex(24)
        self.plans[token] = Plan(now + 300, expected, payload)
        return {"dryRun": True, "token": token, "ttlSeconds": 300, "writable": self.writable,
                "before": expected, "after": digest(payload), "document": doc,
                "added": sorted(after.keys() - before.keys()),
                "removed": sorted(before.keys() - after.keys()),
                "changed": sorted(k for k in before.keys() & after.keys()
                                  if local(before[k]) != local(after[k]))}

    def receipt_path(self, key):
        return self.root / (".zufy-undo-" + key + ".json")

    def apply(self, args):
        plan = self.plans.pop(args["token"], None)
        require(plan and plan.expires > time.monotonic(), "Preflight again", "expired_plan")
        after = digest(plan.payload)
        require(args["confirm"] == after, "Review proposed SHA-256", "mismatch")
        raw = self.read()
        require(digest(raw) == plan.before, "Changed since preflight", "stale")
        receipt = encode({"nonce": secrets.token_hex(16), "after": after,
                          "before": plan.before, "original": None if raw is None else
                          base64.b64encode(raw).decode("ascii")})
        key = digest(receipt)
        replace_file(self.receipt_path(key), receipt)
        require(digest(self.read()) == plan.before, "Changed during apply", "stale")
        replace_file(self.path, plan.payload)
        return {"applied": True, "sha256": after, "receipt": key}

    def undo(self, args):
        path = self.receipt_path(args["receipt"])
        raw = read_file(path, MAX_DESIGN * 2)
        require(digest(raw) == args["receipt"], "Receipt damaged", "bad_receipt")
        try:
            record = decode(raw)
            encoded = record["original"]
            original = None if encoded is None else base64.b64decode(encoded, validate=True)
            require(digest(original) == record["before"], "Backup mismatch", "bad_receipt")
            require(original is None or len(original) <= MAX_DESIGN, "Oversized backup")
            parse_document(original)
            require(args["confirm"] == record["after"] == digest(self.read()),
                    "Undo target changed", "stale")
        except (KeyError, TypeError, ValueError, RecursionError):
            raise Fault("bad_receipt", "Unreadable receipt") from None
        replace_file(self.path, original)
        try:
            path.unlink()
            deleted = True
        except OSError:
            deleted = False
        return {"undone": True, "sha256": digest(original), "receiptRemoved": deleted}

    def call(self, name, args):
        if name in ("apply", "undo"):
            require(self.writable, "Writes disabled at startup", "read_only")
            self.read()
            with exclusive(self.root / ".zufy.lock"):
                return self.apply(args) if name == "apply" else self.undo(args)
        if name == "design_read":
            raw = self.read()
            return {"sha256": digest(raw), "document": parse_document(raw), "writable": self.writable}
        if name in ("dry_run", "design_write"):
            raw = self.read()
            if "document" in args:
                require("id" not in args and "props" not in args, "Choose replacement or patch")
                doc = args["document"]
            else:
                require("id" in args and args.get("props"), "Expected id and nonempty props")
                doc = parse_document(raw)
                require(doc is not None, "No design to patch", "not_found")
                node = validate(doc).get(args["id"])
                require(node is not None, "Unknown element id", "not_found")
                if doc["schema"] == DESIGNER:
                    require(args["props"].keys() <= DEFAULTS.keys(), "Unsupported designer patch fields")
                    node.update(args["props"])
                else:
                    node.setdefault("props", {}).update(args["props"])
            return self.stage(raw, doc, args["expected"])
        doc = args["document"] if "document" in args else parse_document(self.read())
        require(doc is not None, "No design", "not_found")
        if name == "design_validate":
            size = len(serialize(doc))
            return {"valid": True, "nodes": len(validate(doc)), "encodedBytes": size}
        if name == "design_preview":
            return {"format": "svg", "approximate": True, "content": preview(doc)}
        if name == "design_export":
            fmt = args.get("format", "json")
            return {"format": fmt, "content": cpp(doc) if fmt == "cpp" else serialize(doc).decode()}
        raise Fault("unknown", "Unknown operation")
