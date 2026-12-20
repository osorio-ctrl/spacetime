#!/usr/bin/env python3
"""Write the fixed-format update index consumed by UpdateChannel."""
from pathlib import Path
from hashlib import sha256
import re
import sys
apk = Path(sys.argv[1])
version = int(sys.argv[2])
revision = sys.argv[3]
if not (0 < version <= 2100000000 and re.fullmatch('[0-9a-f]{40}',revision)):
    raise ValueError("Expected Android versionCode and full Git revision")
data = apk.read_bytes()
if not 0 < len(data) <= 134217728:
    raise ValueError("Invalid APK length")
apk.with_name("version.txt").write_text(
    f"{version} {len(data)} {sha256(data).hexdigest()} {revision}\n", encoding="ascii")
