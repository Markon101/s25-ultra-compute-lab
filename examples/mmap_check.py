# SPDX-License-Identifier: MIT
"""Untimed read/mmap parity using an owned, bounded synthetic file."""
import hashlib
import mmap
from pathlib import Path
import tempfile


def main():
    block = bytes(range(256)) * 4096
    with tempfile.TemporaryDirectory(dir=".") as scratch:
        path = Path(scratch) / "fixture.bin"
        with path.open("xb") as handle:
            handle.write(block)
        with path.open("rb") as handle:
            sequential = hashlib.file_digest(handle, "sha256").hexdigest()
            with mmap.mmap(handle.fileno(), 0, access=mmap.ACCESS_READ) as view:
                mapped = hashlib.sha256(view).hexdigest()
        if mapped != sequential:
            raise SystemExit("read/mmap parity failed")
    print(f"read/mmap exact SHA-256 match for {len(block)} synthetic bytes")


if __name__ == "__main__":
    main()
