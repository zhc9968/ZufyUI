"""vNext file formats, kept separate from the rendering and RPC code."""
import re

from common import require

DESIGNER = "zufyui.designer.v1"
DECL = "zufyui.decl.v1"
DEFAULTS = dict(width=0, height=0, spacing=0, padding=0, fontSize=14,
                value=0.65, checked=False, enabled=True, text="", placeholder="")
RANGES = {"width": (0, 4096), "height": (0, 4096), "spacing": (0, 256),
          "padding": (0, 256), "fontSize": (8, 96), "value": (0, 1)}
CONTAINERS = ("Column", "Row", "Card")
KINDS = CONTAINERS + ("Label", "Button", "TextBox", "CheckBox", "Toggle", "Progress")


def check_designer(doc):
    require(set(doc) == {"schema", "root", "nextId"} and type(doc["nextId"]) is int
            and 1 <= doc["nextId"] <= 10000000, "Invalid designer document or nextId")
    index = {}

    def walk(node, depth):
        require(depth <= 24 and len(index) < 512, "Excessive depth or node count")
        require(isinstance(node, dict) and set(node) == set(DEFAULTS) | {"id", "type", "children"},
                "Missing or unsupported designer fields")
        key, kind = node["id"], node["type"]
        require(isinstance(key, str) and re.fullmatch(r"[A-Za-z0-9_.-]{1,128}", key)
                and key not in index, "Invalid or duplicate designer id")
        require(kind in KINDS and (depth or kind == "Column"), key + " invalid type")
        index[key] = node
        for name, (low, high) in RANGES.items():
            value = node[name]
            require(type(value) in (float, int) and low <= value <= high, key + " invalid " + name)
        for name in ("enabled", "checked"):
            require(type(node[name]) is bool, key + " invalid " + name)
        for name in ("text", "placeholder"):
            value = node[name]
            require(isinstance(value, str) and len(value) <= 2048 and not re.search(
                r"[\x00-\x08\x0b\x0c\x0e-\x1f\ufffe\uffff]", value), key + " invalid " + name)
        require(isinstance(node["children"], list) and (kind in CONTAINERS or not node["children"]),
                key + " invalid children")
        for child in node["children"]:
            walk(child, depth + 1)

    walk(doc["root"], 0)
    return index


def wire_node(node):
    """Designer -> approximate, non-persistent wireframe input only."""
    kind = node["type"]
    props = {k: node[k] for k in ("width", "height", "spacing") if node[k]}
    if kind not in CONTAINERS:
        text = node["text"] or node["placeholder"]
        if kind in ("CheckBox", "Toggle"):
            text = ("☑ " if node["checked"] else "☐ ") + text
        elif kind == "Progress":
            text = f'{node["value"]:.0%}'
        props["text"] = text
    return {"id": node["id"], "props": props,
            "type": {"Column": "ColumnBox", "Card": "ColumnBox", "Row": "RowBox"}.get(kind, kind),
            "children": [wire_node(n) for n in node["children"]]}


def inspection(text, section):
    """Read an exported QueryInspection reply. Preserve exact strings and record truncation."""
    require(isinstance(text, str), "Expected inspection text")
    lines = text.splitlines()
    require(lines and lines[0] == "OK", "Inspection unavailable or failed", "unavailable")
    fields = {}
    for line in lines[1:]:
        key, sep, value = line.partition("=")
        require(sep and key and key not in fields, "Malformed inspection fields")
        fields[key] = value
    commands, prefixes = {
        "frame_stats": (("24", "25"), ("frame.",)),
        "present_damage": (("24", "25"), ("present.", "damage.", "trace.")),
        "paint_plan": (("25",), ("paint.",)),
        "cache": (("26", "24"), ("cache.", "styleCache.", "backdrop.")),
    }[section]
    require(fields.get("schema") == "zufyui-inspection/1" and fields.get("command") in commands,
            "Unexpected inspection version or command")
    data = {k: v for k, v in fields.items() if k.startswith(prefixes)}
    require(data, "No matching inspection fields", "unavailable")
    data.update({k: v for k, v in fields.items() if k.startswith(("window.", "trace."))
                 or k in ("command", "schema", "frame.number")})
    return data



def debugger_snapshot(text):
    """Parse SaveSnapshot sections by command, excluding error logs and unrelated queries."""
    text = text.replace("\r\n", "\n")
    parts = re.split(r"^===== [^\n]* \(cmd ([0-9]+)\) =====\n", text, flags=re.M)
    require(parts[0].startswith("# ZufyUI ") and len(parts) > 1, "Unknown debugger capture")
    result = {"meta": {"capture": parts[0].strip()}}
    seen = set()
    for cmd, payload in zip(parts[1::2], parts[2::2]):
        require(cmd not in seen, "Duplicate snapshot section")
        seen.add(cmd)
        payload = payload.strip("\n")
        if cmd in ("24", "25", "26"):
            result.setdefault("inspection", {})[cmd] = payload
        elif cmd in ("3", "4") and payload:
            result["zuf1_frame" if cmd == "3" else "zuf1_tree"] = payload
    return result
