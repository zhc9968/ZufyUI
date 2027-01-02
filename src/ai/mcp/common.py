"""Dependency-free primitives shared by the transport and local adapters."""
import hashlib
import json
import math
import stat

LIMIT = 1024 * 1024


class Fault(Exception):
    def __init__(self, code, message):
        self.code = code
        super().__init__(message)


def require(ok, message, code="invalid_data"):
    if not ok:
        raise Fault(code, message)


def unique(items):
    obj = {}
    for key, value in items:
        if key in obj:
            raise ValueError("duplicate key")
        obj[key] = value
    return obj


def number(s):
    v = float(s)
    if not math.isfinite(v):
        raise ValueError("nonfinite")
    return v


def decode(data):
    obj = json.loads(data.decode("utf-8-sig"), object_pairs_hook=unique,
                     parse_float=number, parse_constant=number)
    # Also reject escaped lone surrogates and excessive depth.
    stack = [(obj, 0)]
    while stack:
        item, depth = stack.pop()
        if depth > 100:
            raise ValueError("too deep")
        if isinstance(item, str):
            item.encode("utf-8")
        elif isinstance(item, dict):
            stack.extend((key, depth + 1) for key in item)
            stack.extend((v, depth + 1) for v in item.values())
        elif isinstance(item, list):
            stack.extend((v, depth + 1) for v in item)
    return obj


def encode(obj):
    return json.dumps(obj, allow_nan=False, ensure_ascii=False,
                      separators=(",", ":")).encode("utf-8")


def digest(data):
    return "missing" if data is None else hashlib.sha256(data).hexdigest()


def check_file(path):
    try:
        meta = path.lstat()
    except FileNotFoundError:
        return False
    require(stat.S_ISREG(meta.st_mode) and
            not getattr(meta, "st_file_attributes", 0) & stat.FILE_ATTRIBUTE_REPARSE_POINT,
            "Expected regular local file without redirection", "unsafe_path")
    return True


def read_file(path, limit=LIMIT, optional=False):
    if not check_file(path):
        if optional:
            return None
        raise Fault("not_found", "File unavailable")
    with path.open("rb") as stream:
        data = stream.read(limit + 1)
    require(len(data) <= limit, "File exceeds byte limit", "too_large")
    return data
