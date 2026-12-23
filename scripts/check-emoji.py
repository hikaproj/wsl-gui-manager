#!/usr/bin/env python3
"""Check that the repository contains no emoji characters.

Scans text files (source, documentation, installer scripts, resource files) and
file names. Binary files and build output directories are skipped.

Exit code 0 when zero emoji are found, 1 otherwise.
"""
import os
import sys

SKIP_DIRS = {".git", "build", "dist", "out", "node_modules", "__pycache__"}
SKIP_EXTS = {
    ".ico", ".png", ".bmp", ".jpg", ".jpeg", ".gif", ".webp", ".exe", ".dll",
    ".zip", ".tar", ".gz", ".xz", ".tgz", ".vhdx", ".pdf", ".woff", ".woff2",
}


def is_emoji(cp: int) -> bool:
    if 0x1F000 <= cp <= 0x1FAFF:
        return True
    if 0x1F1E6 <= cp <= 0x1F1FF:
        return True
    if 0x2600 <= cp <= 0x27BF:
        return True
    if 0x2300 <= cp <= 0x23FF:
        return True
    if 0x2B00 <= cp <= 0x2BFF:
        return True
    if cp in (0xFE0F, 0x200D, 0x20E3, 0x00A9, 0x00AE, 0x2122, 0x203C, 0x2049):
        return True
    return False


def main() -> int:
    root = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), ".."))
    hits = []
    scanned = 0
    for dirpath, dirnames, filenames in os.walk(root):
        dirnames[:] = [d for d in dirnames if d not in SKIP_DIRS]
        for name in dirnames + filenames:
            for ch in name:
                if is_emoji(ord(ch)):
                    hits.append((os.path.join(dirpath, name), 0, ch, "file name"))
        for name in filenames:
            ext = os.path.splitext(name)[1].lower()
            if ext in SKIP_EXTS:
                continue
            path = os.path.join(dirpath, name)
            try:
                with open(path, "rb") as fh:
                    data = fh.read()
            except OSError:
                continue
            if b"\x00" in data[:4096]:
                continue
            try:
                text = data.decode("utf-8")
            except UnicodeDecodeError:
                text = data.decode("utf-8", errors="replace")
            scanned += 1
            for lineno, line in enumerate(text.splitlines(), 1):
                for ch in line:
                    cp = ord(ch)
                    if is_emoji(cp):
                        hits.append((path, lineno, ch, f"U+{cp:04X}"))

    if hits:
        for path, lineno, ch, info in hits:
            print(f"EMOJI FOUND {path}:{lineno}: {info}")
        print(f"emoji found: {len(hits)} (scanned {scanned} text files)")
        return 1
    print(f"emoji found: 0 (scanned {scanned} text files)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
