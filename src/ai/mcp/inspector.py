"""Read-only snapshot adapter. The executable and file are host configuration."""
import math
import queue
import re
import subprocess
import threading
import time

from native import debugger_snapshot, inspection
from common import Fault, LIMIT, decode, encode, read_file, require


def bridge_read(command, section, timeout):
    deadline = time.monotonic() + timeout
    try:
        proc = subprocess.Popen(command, shell=False, stdin=subprocess.PIPE,
                                stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
    except OSError:
        raise Fault("bridge_start", "Cannot start configured adapter") from None
    replies = queue.Queue(maxsize=1)

    def exchange():
        try:
            with proc.stdout, proc.stdin:
                proc.stdin.write(encode({"op": "snapshot", "section": section}) + b"\n")
                proc.stdin.close()
                replies.put(proc.stdout.read(LIMIT + 1))
        except OSError:
            replies.put(None)

    # Avoid communicate() waiting on inherited output handles after a timeout.
    try:
        threading.Thread(target=exchange, daemon=True).start()
        data = replies.get(timeout=max(0, deadline - time.monotonic()))
        require(data is not None, "Adapter I/O failed", "bridge_io")
        require(len(data) <= LIMIT, "Adapter output too large", "too_large")
        status = proc.wait(timeout=max(0, deadline - time.monotonic()))
        require(status == 0, "Adapter exited unsuccessfully", "bridge_exit")
        return data
    except (queue.Empty, subprocess.TimeoutExpired):
        raise Fault("timeout", "Adapter deadline exceeded") from None
    finally:
        if proc.poll() is None:
            proc.kill()
            try:
                proc.wait(timeout=0.25)
            except subprocess.TimeoutExpired:
                pass


def parse_tree(text):
    require(isinstance(text, str), "Expected ZUF1 tree text")
    roots, stack = [], []
    for line in text.splitlines():
        header = re.fullmatch(r"Window hwnd=(0x[0-9a-fA-F]+)", line)
        if header:
            stack = [{"type": "Window", "hwnd": header[1], "children": []}]
            roots.append(stack[0])
            continue
        parts = line.lstrip(" ").split("\t")
        spaces = len(line) - len(line.lstrip(" "))
        depth = spaces // 2
        require(len(parts) == 4 and not spaces % 2 and 1 <= depth <= len(stack)
                and depth <= 40 and parts[0], "Ambiguous ZUF1 element")
        bounds = re.fullmatch(r"(-?\d+),(-?\d+) (-?\d+)x(-?\d+)", parts[3])
        require(bounds, "Invalid ZUF1 bounds")
        node = dict(type=parts[0], name=parts[1], id=parts[2],
                    rectDIP=list(map(int, bounds.groups())), children=[])
        del stack[depth:]
        stack[-1]["children"].append(node)
        stack.append(node)
    require(roots, "Empty ZUF1 tree")
    return roots


def parse_frames(text):
    require(isinstance(text, str), "Expected ZUF1 stats text")
    frames = []
    for line in text.splitlines():
        row = {}
        for pair in line.split():
            k, sep, val = pair.partition("=")
            require(sep and k and k not in row, "Invalid ZUF1 field")
            if k == "hwnd":
                require(re.fullmatch(r"0x[0-9a-fA-F]+", val), "Invalid hwnd")
                row[k] = val
            elif val.endswith("ms"):
                require(k + "Ms" not in row, "Duplicate timing")
                row[k + "Ms"] = float(val[:-2])
                require(math.isfinite(row[k + "Ms"]), "Invalid timing")
            else:
                row[k] = int(val)
        require("hwnd" in row and "frame" in row, "Incomplete ZUF1 stats")
        frames.append(row)
    require(frames, "Empty ZUF1 stats")
    return frames


def flatten(roots, args):
    rows = []
    match = args.get("query", "").casefold()

    def visit(node, path, depth):
        require(depth <= 40 and isinstance(node, dict) and
                isinstance(node.get("type"), str), "Bad node or excessive tree depth")
        children = node.get("children", [])
        require(isinstance(children, list), "Expected children array")
        for k in ("name", "id"):
            require(isinstance(node.get(k, ""), str), "Expected string " + k)
        if all(node.get(k) == args[k] for k in ("id", "type") if k in args) and any(
                match in node.get(k, "").casefold() for k in ("id", "name", "type")):
            rows.append({"path": path, "element": {k: v for k, v in node.items()
                                                    if k != "children"}})
        for i, child in enumerate(children):
            visit(child, path + [i], depth + 1)
    for i, root in enumerate(roots):
        visit(root, [i], 0)
    start = args.get("offset", 0)
    return {"total": len(rows), "offset": start,
            "items": rows[start:start + args.get("limit", 50)]}


def load_capture(raw):
    if raw.startswith((b"\xff\xfe", b"\xfe\xff")):
        return debugger_snapshot(raw.decode("utf-16"))
    if raw.startswith((b"# ZufyUI ", b"\xef\xbb\xbf# ZufyUI ")):
        return debugger_snapshot(raw.decode("utf-8-sig"))
    return decode(raw)


class Inspector:
    def __init__(self, file, bridge, timeout):
        self.file, self.bridge, self.timeout = file, bridge, timeout

    def call(self, tool, args):
        section = "tree" if tool == "inspect_elements" else tool
        raw = (bridge_read(self.bridge, section, self.timeout) if self.bridge
               else read_file(self.file))
        try:
            snapshot = load_capture(raw)
            require(isinstance(snapshot, dict), "Snapshot must be an object")
            replies = snapshot.get("inspection", {})
            require(isinstance(replies, dict), "Expected inspection map")
            commands = {"frame_stats": ("24", "25"), "present_damage": ("25", "24"),
                        "paint_plan": ("25",), "cache": ("26", "24")}.get(section, ())
            key = next((k for k in commands if k in replies), None)
            if section in snapshot:
                data = snapshot[section]
            elif key:
                data = inspection(replies[key], section)
                require(data["command"] == key, "Mismatched capture command")
            elif section == "tree" and "zuf1_tree" in snapshot:
                data = parse_tree(snapshot["zuf1_tree"])
            elif section == "frame_stats" and "zuf1_frame" in snapshot:
                data = parse_frames(snapshot["zuf1_frame"])
            else:
                raise Fault("unavailable", "No " + section + " in this capture")
            require(isinstance(data, (list, dict)), "Expected object or list")
            if section == "tree":
                roots = data if isinstance(data, list) else [data]
                page = flatten(roots, args)
                data = page if tool == "inspect_elements" else roots
            return {"source": "bridge" if self.bridge else "file",
                    "meta": snapshot.get("meta", {}), tool: data}
        except (ValueError, RecursionError, OverflowError):
            raise Fault("invalid_data", "Invalid capture encoding or values") from None
