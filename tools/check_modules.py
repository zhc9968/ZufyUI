#!/usr/bin/env python3
"""Validate ZufyUI source module layering and include direction."""

from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parent.parent
INCLUDE = ROOT / "src" / "include"
MODULE_ROOT = INCLUDE / "ZufyUI"
OPTIONAL_MODULE_HEADERS = {
    "modules/ModuleData.h",
}
LOWERCASE_HEADER_UNITS = {
    "ZufyUI.Core.ixx",
    "ZufyUI.Widgets.ixx",
    "ZufyUI.Data.ixx",
    "ZufyUI.Professional.ixx",
}


def layer(rel: Path) -> int:
    s = rel.as_posix()
    if "/core/" in "/" + s or "/style/" in "/" + s:
        return 0
    if s in ("platform/FrameClock.h", "platform/Acrylic.h"):
        return 0
    if "/platform/" in "/" + s or s in ("drawing/Images.h", "drawing/Vector.h"):
        return 1
    if "/controls/" in "/" + s:
        return 2
    if "/data/" in "/" + s or "/charts/" in "/" + s or s == "drawing/Draw.h":
        return 3
    if "/services/" in "/" + s or "/professional/" in "/" + s:
        return 4
    if "/dsl/" in "/" + s:
        return 5
    # Optional declarative companion layer: consumes public core/widgets only
    # and is never included by the imperative modules above it.
    if "/declarative/" in "/" + s:
        return 6
    raise ValueError(f"unclassified module header: {s}")


def resolve_include(source: Path, name: str):
    candidate = (source.parent / name).resolve()
    if candidate.exists():
        return candidate
    candidate = (INCLUDE / name).resolve()
    return candidate if candidate.exists() else None


def main() -> int:
    issues = []
    all_h = sorted(list(MODULE_ROOT.rglob("*.h")) + list(MODULE_ROOT.rglob("*.inl")))
    files = [
        p for p in all_h
        if p.relative_to(MODULE_ROOT).as_posix() not in OPTIONAL_MODULE_HEADERS
    ]
    if not files:
        print("ERROR: no module headers found under src/include/ZufyUI", file=sys.stderr)
        return 1
    for optional in sorted(OPTIONAL_MODULE_HEADERS):
        if not (MODULE_ROOT / optional).exists():
            print(f"ERROR: optional module header is missing: {optional}", file=sys.stderr)
            return 1
    ixx = sorted((MODULE_ROOT / "modules").glob("*.ixx"))
    ixx_names = {p.name for p in ixx}
    missing_units = sorted(LOWERCASE_HEADER_UNITS - ixx_names)
    if missing_units:
        print("ERROR: optional named-module interface is missing: " + ", ".join(missing_units),
              file=sys.stderr)
        return 1
    export_re = re.compile(r'^\s*export\s+module\s+([A-Za-z0-9_.]+)\s*;', re.M)
    import_re = re.compile(r'^\s*export\s+import\s+(?:"([^"]+)"|([A-Za-z0-9_.]+))\s*;', re.M)
    for unit in ixx:
        text = unit.read_text(encoding="utf-8-sig")
        if not export_re.search(text):
            issues.append(f"modules/{unit.name}: missing export module declaration")
        for quoted, named in import_re.findall(text):
            if quoted:
                unit_path = (MODULE_ROOT / "modules" / quoted).resolve()
                if not unit_path.exists():
                    # ModuleData is in modules/; facade headers live in src/include/.
                    unit_path = (INCLUDE / quoted).resolve()
                if not unit_path.exists():
                    issues.append(f"modules/{unit.name}: unresolved export import \"{quoted}\"")
            elif named not in {"ZufyUI.Core", "ZufyUI.Widgets", "ZufyUI.Data", "ZufyUI.Professional"}:
                issues.append(f"modules/{unit.name}: unknown named module import {named}")
    rel_of = {p.resolve(): p.relative_to(MODULE_ROOT).as_posix() for p in files}
    graph = {}
    braces = re.compile(r'^\s*#\s*include\s*"([^"]+)"', re.M)

    for path in files:
        rel = rel_of[path.resolve()]
        src_layer = layer(Path(rel))
        deps = []
        text = path.read_text(encoding="utf-8-sig")
        for name in braces.findall(text):
            target = resolve_include(path, name)
            if target is None:
                issues.append(f"{rel}: unresolved quoted include {name}")
                continue
            if target not in rel_of:
                if target.parent.parent == INCLUDE or target.parent == INCLUDE:
                    issues.append(
                        f"{rel}: internal header includes compatibility facade {name}; "
                        "include the specific module header instead"
                    )
                continue
            target_rel = rel_of[target]
            deps.append(target_rel)
            dst_layer = layer(Path(target_rel))
            if dst_layer > src_layer:
                issues.append(
                    f"{rel} (layer {src_layer}) -> {target_rel} (layer {dst_layer}): "
                    "upward dependency"
                )
        graph[rel] = deps

    visiting = set()
    visited = set()
    stack = []

    def visit(node):
        if node in visiting:
            start = stack.index(node)
            issues.append("dependency cycle: " + " -> ".join(stack[start:] + [node]))
            return
        if node in visited:
            return
        visiting.add(node)
        stack.append(node)
        for dep in graph.get(node, []):
            visit(dep)
        stack.pop()
        visiting.remove(node)
        visited.add(node)

    for node in sorted(graph):
        visit(node)

    if issues:
        for issue in issues[:50]:
            print("ERROR:", issue, file=sys.stderr)
        print(f"Module check failed: {len(issues)} issue(s)", file=sys.stderr)
        return 1

    counts = {}
    for path in files:
        l = layer(Path(rel_of[path.resolve()]))
        counts[l] = counts.get(l, 0) + 1
    print(
        f"OK: {len(files)} module headers/continuation units, acyclic includes, "
        + ", ".join(f"L{k}={v}" for k, v in sorted(counts.items()))
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
