#!/usr/bin/env python3
"""Build the bilingual ZufyUI documentation site.

This is the ZufyUI-specific wrapper around the generic md2html site builder:
- reads the version from src/include/ZufyUI/core/Foundation.h and passes it as --var ZUFYUI_VERSION=...
- selects docs/site.json for the bilingual API site
- maps --lang zh/en to a one-language build rooted at the output directory
- preserves the old API.html / API.en.html entry URLs with redirect pages
- removes legacy single-file API output after a successful site build

The generic converter lives outside this repository and knows nothing about
ZufyUI. Run from the repository root:

    python tools/build_docs.py
    python tools/build_docs.py --md2html ../md2html/zufydocs.py
    python tools/build_docs.py --lang zh
"""

import argparse
import html
import json
import os
import re
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SITE_CONFIG = os.path.join(ROOT, "docs", "site.json")

# Files emitted by the pre-site build_docs.py wrapper. They were intentionally
# gitignored and may already exist in a gh-pages checkout with no md2html
# manifest, so the site builder cannot discover them as stale generated files.
LEGACY_OUTPUT_PATTERNS = (
    re.compile(r"^API\.html$"),
    re.compile(r"^API(?:\.en)?\.\d+\.html$"),
    re.compile(r"^API\.en\.html$"),
    re.compile(r"^API(?:\.en)?\.search\.json$"),
    re.compile(r"^API(?:\.en)?\.md$"),
)


def read_version():
    path = os.path.join(ROOT, "src", "include", "ZufyUI", "core", "Foundation.h")
    with open(path, "r", encoding="utf-8-sig") as f:
        m = re.search(r'ZufyUI_VERSION_STRING\s+L"([^"]+)"', f.read())
    if not m:
        raise SystemExit("ZufyUI_VERSION_STRING not found in src/include/ZufyUI/core/Foundation.h")
    return m.group(1)


def find_md2html(explicit):
    candidates = [
        explicit,
        os.environ.get("MD2HTML", ""),
        os.path.join(ROOT, "..", "md2html", "zufydocs.py"),
        os.path.join(ROOT, "..", "md2html", "mdapi2html.py"),
    ]
    for path in candidates:
        if path and os.path.isfile(path):
            return os.path.abspath(path)
    raise SystemExit(
        "md2html not found. Pass --md2html <path>, set %MD2HTML%, "
        "or place zufydocs.py at ../md2html/"
    )


def load_site_config():
    with open(SITE_CONFIG, "r", encoding="utf-8-sig") as f:
        config = json.load(f)
    if not isinstance(config, dict):
        raise SystemExit("docs/site.json root must be an object")
    return config


def prepare_config(lang):
    """Return the manifest to build and, for single-language builds, its path.

    The temporary manifest stays beside docs/site.json so every relative source
    and asset path remains unchanged.
    """
    if lang == "both":
        return SITE_CONFIG, None

    config = load_site_config()
    variants = config.get("variants")
    if not isinstance(variants, list):
        raise SystemExit("docs/site.json must define variants for --lang zh/en")
    selected = [
        item for item in variants
        if isinstance(item, dict)
        and (item.get("locale") == lang or item.get("ui_lang") == lang)
    ]
    if len(selected) != 1:
        raise SystemExit(
            "docs/site.json does not contain exactly one %s variant" % lang
        )
    variant = dict(selected[0])
    variant["prefix"] = ""
    config["variants"] = [variant]
    build = config.setdefault("build", {})
    build["lang"] = lang

    fd, path = tempfile.mkstemp(
        prefix=".site-build-%s-" % lang,
        suffix=".json",
        dir=os.path.dirname(SITE_CONFIG),
    )
    try:
        with os.fdopen(fd, "w", encoding="utf-8", newline="\n") as f:
            json.dump(config, f, ensure_ascii=False, indent=2)
            f.write("\n")
    except Exception:
        os.remove(path)
        raise
    return path, path


def remove_legacy_outputs(out_dir):
    if not os.path.isdir(out_dir):
        return
    for name in os.listdir(out_dir):
        if any(pattern.match(name) for pattern in LEGACY_OUTPUT_PATTERNS):
            path = os.path.join(out_dir, name)
            if os.path.isfile(path):
                os.remove(path)


def write_redirect(path, target, label, language):
    escaped_target = html.escape(target, quote=True)
    message = "正在前往文档：" if language == "zh" else "Redirecting to documentation:"
    document = """<!doctype html>
<html lang="{language}">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>{label}</title>
  <script>
    (function () {{
      var target = {target_json};
      location.replace(target + location.hash);
    }})();
  </script>
  <noscript><meta http-equiv="refresh" content="0; url={escaped_target}"></noscript>
</head>
<body>
  <p>{message} <a href="{escaped_target}">{label}</a></p>
</body>
</html>
""".format(
        language="zh-CN" if language == "zh" else "en",
        message=message,
        label=html.escape(label),
        target_json=json.dumps(target),
        escaped_target=escaped_target,
    )
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write(document)


def install_legacy_entrypoints(out_dir, lang):
    zh_target = "api/"
    en_target = "en/api/" if lang == "both" else "api/"
    entries = []
    if lang in ("zh", "both"):
        entries.append(("API.html", zh_target, "ZufyUI API", "zh"))
    if lang in ("en", "both"):
        entries.append(("API.en.html", en_target, "ZufyUI API (English)", "en"))

    for filename, target, label, language in entries:
        destination = os.path.join(out_dir, target, "index.html")
        if not os.path.isfile(destination):
            raise SystemExit(
                "cannot create compatibility redirect %s: missing %s"
                % (filename, destination)
            )
        write_redirect(os.path.join(out_dir, filename), target, label, language)


def main():
    ap = argparse.ArgumentParser(description="Build the ZufyUI API documentation site.")
    ap.add_argument("--md2html", default="", help="path to mdapi2html.py")
    ap.add_argument(
        "--out-dir",
        default=os.path.join(ROOT, "docs", "site"),
        help="site output directory (default: docs/site)",
    )
    ap.add_argument(
        "--icon",
        default="",
        help="override the favicon configured in docs/site.json",
    )
    ap.add_argument(
        "--lang",
        choices=("zh", "en", "both"),
        default="both",
        help="site languages to build (default: both)",
    )
    ap.add_argument(
        "--toc-depth",
        type=int,
        default=3,
        help="in-page outline depth (default: 3)",
    )
    args = ap.parse_args()

    md2html = find_md2html(args.md2html)
    version = read_version()
    out_dir = os.path.abspath(args.out_dir)
    os.makedirs(out_dir, exist_ok=True)
    config_path, temporary_config = prepare_config(args.lang)

    cmd = [
        sys.executable,
        md2html,
        "--site",
        config_path,
        "--outdir",
        out_dir,
        "--toc-depth",
        str(args.toc_depth),
        "--var",
        "ZUFYUI_VERSION=" + version,
    ]
    if args.icon:
        icon = os.path.abspath(args.icon)
        if not os.path.isfile(icon):
            raise SystemExit("icon not found: %s" % icon)
        cmd += ["--icon", icon]

    try:
        print(" ".join(cmd))
        subprocess.check_call(cmd)
    finally:
        if temporary_config and os.path.exists(temporary_config):
            os.remove(temporary_config)

    remove_legacy_outputs(out_dir)
    install_legacy_entrypoints(out_dir, args.lang)
    print("docs built: version %s (%s) -> %s" % (version, args.lang, out_dir))


if __name__ == "__main__":
    main()
