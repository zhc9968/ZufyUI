"""Small, strict independent design interchange subset and offline renderers."""
from html import escape
import json
import re

from common import require, encode
from native import DECL, DESIGNER, check_designer, wire_node

MAX_DESIGN = 128 * 1024
BOXES = ("RowBox", "ColumnBox")
TYPES = BOXES + ("Label", "Button")


def kind_of(node):
    return {"Column": "ColumnBox", "Row": "RowBox"}.get(node["type"], node["type"])


def validate(doc):
    require(isinstance(doc, dict) and len(encode(doc)) + 1 <= MAX_DESIGN, "Expected design object up to 128 KiB")
    if doc.get("schema") == DESIGNER:
        return check_designer(doc)
    decl = doc.get("schema") == DECL
    require(isinstance(doc, dict) and set(doc) == {"schema", "root"} and
            doc["schema"] in (DECL, "zufyui.ui.v1"), "Expected supported schema and root")
    index = {}

    def visit(node, path, depth):
        require(depth <= 24 and len(index) < 512, "Limit is 512 nodes and depth 24")
        require(isinstance(node, dict) and node.keys() <= {"type", "id", "props", "children"},
                path + " unexpected fields or invalid node")
        kind, key = node.get("type"), node.get("id")
        if decl:
            require(kind in ("Column", "Row", "Label", "Button"), path + " unsupported decl type")
            require(isinstance(key, str) and re.match(r"[A-Za-z_]", key), path + " invalid decl id")
            kind = kind_of(node)
        require(kind in (BOXES if depth == 0 else TYPES), path + " unsupported type")
        require(isinstance(key, str) and re.fullmatch(r"[A-Za-z0-9_.-]{1,128}", key)
                and key not in index, path + " missing, invalid or duplicate id")
        index[key] = node
        props, children = node.get("props", {}), node.get("children", [])
        allowed = {"width", "height", "spacing" if kind in BOXES else "text"}
        require(isinstance(props, dict) and props.keys() <= allowed, path + " unsupported props")
        require(isinstance(children, list) and (kind in BOXES or not children),
                path + " invalid children")
        for prop, value in props.items():
            if prop == "text":
                valid = isinstance(value, str) and len(value) <= 2048 and not re.search(
                    r"[\x00-\x08\x0b\x0c\x0e-\x1f\ufffe\uffff]", value)
            else:
                valid = type(value) in (int, float) and (0 if prop == "spacing" else 0.01) <= value <= (2048 if decl and prop == "spacing" else 16384)
            require(valid, path + " invalid " + prop)
        for i, child in enumerate(children):
            visit(child, f"{path}.children[{i}]", depth + 1)

    visit(doc["root"], "root", 0)
    return index


def serialize(doc):
    validate(doc)
    # Only the legacy designer.v1 wire format needs ASCII escaping.
    payload = json.dumps(doc, ensure_ascii=doc["schema"] == DESIGNER, allow_nan=False,
                         separators=(",", ":")).encode("utf-8") + b"\n"
    require(len(payload) <= MAX_DESIGN, "Encoded design exceeds 128 KiB", "too_large")
    return payload


def preview(doc):
    """Wireframe only. DIPs at unit scale, intrinsic leaf sizes, no text measurement."""
    validate(doc)
    out = []

    def draw(node, x, y):
        kind, props = kind_of(node), node.get("props", {})
        row, box = kind == "RowBox", kind in BOXES
        spacing = props.get("spacing", 0)
        pos = len(out)
        out.append("")
        dx = dy = 0
        for i, child in enumerate(node.get("children", [])):
            if i:
                if row:
                    dx += spacing
                else:
                    dy += spacing
            w, h = draw(child, x + dx, y + dy)
            dx, dy = (dx + w, max(dy, h)) if row else (max(dx, w), dy + h)
        width = props.get("width", dx or 144)
        height = props.get("height", dy or 36)
        fill = {"Button": "#16655a", "Label": "#f1f5f9"}.get(kind, "#ffffff")
        out[pos] = (f'<svg x="{x:g}" y="{y:g}" width="{width:g}" height="{height:g}" '
                    f'overflow="hidden"><title>{node["id"]}</title>'
                    f'<rect width="100%" height="100%" rx="5" fill="{fill}" stroke="#b8c6d4"/>')
        if not box:
            ink = "#ffffff" if kind == "Button" else "#203040"
            text = escape(props.get("text", ""))
            out.append(f'<text x="8" y="50%" dy=".35em" fill="{ink}">{text}</text>')
        out.append("</svg>")
        return width, height

    root = wire_node(doc["root"]) if doc["schema"] == DESIGNER else doc["root"]
    w, h = draw(root, 0, 0)
    return (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {w:g} {h:g}" '
            'font-family="Segoe UI, sans-serif" font-size="14">' + "".join(out) + "</svg>")


def wide(text):
    # Encode non-ASCII and controls as exact Windows UTF-16 code units.
    # Escape every unit when needed to prevent variable-length hex escapes.
    if text.isascii() and text.isprintable() and "?" not in text:
        return "L" + json.dumps(text)
    data = text.encode("utf-16le")
    return 'L"' + "".join(f"\\x{data[i+1]:02X}{data[i]:02X}" for i in range(0, len(data), 2)) + '"'


def cpp(doc):
    validate(doc)
    require(doc["schema"] != DESIGNER, "Legacy designer.v1 does not support C++ export", "unsupported")
    lines = ['#include "ZufyUI.h"', '#include "ZufyUIWidgets.h"', "#include <memory>",
             "", "inline void InstallDesign(ZufyUI::Window& window) {"]
    seq = iter(range(512))

    def emit(node):
        kind, props = kind_of(node), node.get("props", {})
        name = f"n{next(seq)}"
        arg = "" if kind in BOXES else wide(props.get("text", ""))
        lines.append(f"    auto {name} = std::make_shared<ZufyUI::{kind}>({arg});")
        lines.append(f'    {name}->SetAutomationId({wide(node["id"])});')
        for key in ("width", "height", "spacing"):
            if key in props:
                lines.append(f"    {name}->Set{key.title()}({float(props[key])!r}f);")
        for child in node.get("children", []):
            child_name = emit(child)
            lines.append(f"    {name}->AddChild({child_name});")
        return name

    root = emit(doc["root"])
    lines.extend([f"    window.SetRootLayout({root});", "}", ""])
    return "\n".join(lines)
