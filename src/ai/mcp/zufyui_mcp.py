"""ZufyUI experimental stdio MCP server. No import-time I/O."""
import argparse
import math
from pathlib import Path
import re
import sys

from common import LIMIT, Fault, decode, encode
from inspector import Inspector
from workspace import Workspace

HERE = Path(__file__).resolve().parent
VERSIONS = ("2025-11-25", "2025-06-18")
DEBUG = ("inspect_elements", "tree", "frame_stats", "present_damage", "paint_plan", "cache")


def string(size=128, **kwargs):
    return dict(type="string", minLength=1, maxLength=size, **kwargs)


def integer(low, high):
    return dict(type="integer", minimum=low, maximum=high)


def spec(name, description, fields=None, required=(), write=False):
    return {"name": name, "description": description,
            "inputSchema": {"type": "object", "properties": fields or {},
                            "additionalProperties": False, "required": list(required)},
            "annotations": {"readOnlyHint": not write, "destructiveHint": write,
                            "openWorldHint": False}}


def catalog():
    tools = [spec("inspect_elements", "Filter by exact id/type or substring query. Paths start at window index.",
                  {"id": string(512), "type": string(), "query": string(256),
                   "offset": integer(0, 1000000), "limit": integer(1, 200)})]
    for name, desc in zip(DEBUG[1:], (
            "Read captured element trees. ZUF1 includes visible accessible elements only.",
            "Read per-window captured frame timings in milliseconds.",
            "Read exported damage counters and available pixel rectangles.",
            "Read exported paint order and paint operations.",
            "Read exported cache counters and byte usage.")):
        tools.append(spec(name, desc))
    doc = {"type": "object", "description": "zufyui.decl.v1 (Column/Row, Label/Button), zufyui.ui.v1 (ColumnBox/RowBox) or legacy zufyui.designer.v1. Require unique ids. See design_read."}
    sha = string(64, pattern="^[0-9a-f]{64}$")
    expected = string(64, pattern="^(missing|[0-9a-f]{64})$")
    tools.extend([
        spec("design_read", "Read design.json and raw SHA-256 or missing."),
        spec("design_validate", "Validate supplied or current design.", {"document": doc}),
        spec("design_preview", "Generate approximate offline SVG wireframe.", {"document": doc}),
        spec("design_export", "Return JSON or Windows C++ source in memory. Native designer supports JSON only.",
             {"document": doc, "format": string(4, enum=["json", "cpp"])}),
        spec("design_write", "Stage a replacement only. Review it before apply.",
             {"document": doc, "expected": expected}, ("document", "expected")),
        spec("dry_run", "Stage document or id + props patch against current hash. No disk write.",
             {"document": doc, "expected": expected, "id": string(), "props": {"type": "object"}},
             ("expected",)),
        spec("apply", "After explicit user review, commit staged design. Confirm proposed after SHA-256.",
             {"token": string(48, pattern="^[0-9a-f]{48}$"), "confirm": sha},
             ("token", "confirm"), True),
        spec("undo", "After user review restore original bytes, or remove newly created design. Confirm current SHA-256.",
             {"receipt": sha, "confirm": sha}, ("receipt", "confirm"), True)
    ])
    return {t["name"]: t for t in tools}


class RpcError(Exception):
    def __init__(self, code, message):
        self.code = code
        super().__init__(message)


def params_ok(ok, message="Invalid parameters"):
    if not ok:
        raise RpcError(-32602, message)


def check_args(schema, args):
    props = schema["properties"]
    params_ok(isinstance(args, dict) and set(schema["required"]) <= args.keys() <= props.keys())
    for key, value in args.items():
        rule = props[key]
        if rule["type"] == "integer":
            ok = type(value) is int and rule["minimum"] <= value <= rule["maximum"]
        elif rule["type"] == "object":
            ok = isinstance(value, dict)
        else:
            ok = (isinstance(value, str) and rule["minLength"] <= len(value) <= rule["maxLength"]
                  and ("enum" not in rule or value in rule["enum"])
                  and ("pattern" not in rule or re.fullmatch(rule["pattern"], value)))
        params_ok(ok, "Invalid argument " + key)


def result(value, failed=False):
    raw = encode(value)
    if len(raw) > 2 * LIMIT:
        raise Fault("too_large", "Result exceeds 2 MiB")
    return {"content": [{"type": "text", "text": raw.decode("utf-8")}],
            "structuredContent": value, "isError": failed}


class Server:
    def __init__(self, inspector, designs=None):
        self.inspector = inspector
        self.designs = designs
        self.tools = catalog()
        self.state = "new"

    def dispatch(self, method, params):
        params_ok(isinstance(params, dict))
        params_ok(isinstance(params.get("_meta", {}), dict))
        p = {k: v for k, v in params.items() if k != "_meta"}
        if method == "ping":
            params_ok(not p)
            return {}
        if method == "initialize":
            if self.state != "new":
                raise RpcError(-32600, "Already initialized")
            info = p.get("clientInfo")
            version = p.get("protocolVersion")
            params_ok(isinstance(version, str) and version and
                      isinstance(p.get("capabilities"), dict) and isinstance(info, dict)
                      and all(isinstance(info.get(k), str) for k in ("name", "version")))
            self.state = "starting"
            return {"protocolVersion": version if version in VERSIONS else VERSIONS[0],
                    "capabilities": {"tools": {"listChanged": False}},
                    "serverInfo": {"name": "zufyui-lab", "version": "0.1.0"}}
        if method not in ("tools/list", "tools/call"):
            raise RpcError(-32601, "Method not found")
        if self.state != "ready":
            raise RpcError(-32002, "Initialization incomplete")
        if method == "tools/list":
            params_ok(not p)
            return {"tools": list(self.tools.values())}
        name, args = p.get("name"), p.get("arguments", {})
        params_ok(p.keys() <= {"name", "arguments"} and isinstance(name, str)
                  and name in self.tools, "Unknown tool or malformed call")
        check_args(self.tools[name]["inputSchema"], args)
        try:
            adapter = self.inspector if name in DEBUG else self.designs
            return result(adapter.call(name, args))
        except Fault as error:
            return result({"code": error.code, "message": str(error)}, True)
        except OSError:
            return result({"code": "io_error", "message": "Local I/O failed"}, True)

    def respond(self, raw):
        ident = None
        try:
            try:
                request = decode(raw)
            except (ValueError, RecursionError, OverflowError):
                raise RpcError(-32700, "Parse error") from None
            if (not isinstance(request, dict) or request.get("jsonrpc") != "2.0"
                    or not isinstance(request.get("method"), str)):
                raise RpcError(-32600, "Invalid request")
            method, params = request["method"], request.get("params", {})
            if "id" not in request:
                if (method == "notifications/initialized" and self.state == "starting"
                        and isinstance(params, dict)):
                    self.state = "ready"
                return None
            if type(request["id"]) not in (int, str):
                raise RpcError(-32600, "Invalid id")
            ident = request["id"]
            return {"jsonrpc": "2.0", "id": ident, "result": self.dispatch(method, params)}
        except RpcError as error:
            detail = dict(code=error.code, message=str(error))
        except Exception:
            detail = dict(code=-32603, message="Internal error")
        return {"jsonrpc": "2.0", "id": ident, "error": detail}

    def serve(self, source, sink):
        while line := source.readline(LIMIT + 2):
            if len(line.rstrip(b"\r\n")) > LIMIT or (not line.endswith(b"\n") and len(line) > LIMIT):
                while line and not line.endswith(b"\n"):
                    line = source.readline(LIMIT)
                response = {"jsonrpc": "2.0", "id": None,
                            "error": {"code": -32600, "message": "Frame exceeds 1 MiB"}}
            else:
                response = self.respond(line)
            if response is not None:
                sink.write(encode(response) + b"\n")
                sink.flush()


def main():
    parser = argparse.ArgumentParser(description=__doc__, allow_abbrev=False)
    inputs = parser.add_mutually_exclusive_group()
    inputs.add_argument("--snapshot", type=Path, default=HERE / "snapshot.json")
    inputs.add_argument("--bridge", nargs=argparse.REMAINDER, help="trusted adapter argv, must be last")
    parser.add_argument("--timeout", type=float, default=2)
    parser.add_argument("--workspace", type=Path, help="existing local directory for design.json")
    parser.add_argument("--allow-write", action="store_true")
    options = parser.parse_args()
    if options.allow_write and options.workspace is None:
        parser.error("--allow-write requires explicit --workspace")
    if options.workspace is not None and not options.workspace.is_dir():
        parser.error("workspace must be an existing directory")
    if not math.isfinite(options.timeout) or not 0.05 <= options.timeout <= 30 or options.bridge == []:
        parser.error("Need a nonempty bridge command and a timeout in [0.05, 30]")
    service = Server(Inspector(options.snapshot, options.bridge, options.timeout),
                     Workspace(options.workspace or HERE, options.allow_write))
    try:
        service.serve(sys.stdin.buffer, sys.stdout.buffer)
    except BrokenPipeError:
        pass


if __name__ == "__main__":
    main()
