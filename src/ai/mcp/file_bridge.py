"""One-shot reference process adapter for the host-configured snapshot."""
import sys
from pathlib import Path

from common import LIMIT, decode, encode, read_file
from inspector import load_capture


def main():
    if len(sys.argv) != 2:
        return 2
    request = decode(sys.stdin.buffer.readline(1024))
    if request.get("op") != "snapshot" or request.get("section") not in (
            "tree", "frame_stats", "present_damage", "paint_plan", "cache"):
        return 2
    payload = encode(load_capture(read_file(Path(sys.argv[1]))))
    if len(payload) > LIMIT:
        return 3
    sys.stdout.buffer.write(payload + b"\n")
    return 0


if __name__ == "__main__":
    sys.exit(main())
