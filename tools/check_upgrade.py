#!/usr/bin/env python3
"""Static Android package upgrade checks for a pair of APKs."""
import os
from pathlib import Path
import re
import subprocess
import sys
from hashlib import sha256

sdk = Path(os.environ["ANDROID_HOME"]) / "build-tools" / "35.0.0"
def identify(path):
    cert = subprocess.check_output([sdk/"apksigner","verify","--print-certs",path],text=True)
    sig = re.findall(r"certificate SHA-256 digest: ([0-9a-f]{64})",cert)
    if len(sig)!=1:
        raise ValueError("Expected a single APK signer")
    badging = subprocess.check_output([sdk/"aapt2","dump","badging",path], text=True)
    name, code = re.search(r"package: name='([^']+)' versionCode='(\d+)'",badging).groups()
    arch = re.search(r"native-code: (.+)",badging).group(1)
    print(name,code,arch,sig[0],sha256(Path(path).read_bytes()).hexdigest())
    return name, arch, sig, int(code)
previous = identify(sys.argv[1])
candidate = identify(sys.argv[2])
if previous[:3]!=candidate[:3] or candidate[-1]<=previous[-1]:
    raise SystemExit("REJECTED")
print("Compatible package, architecture, certificate, increasing version")
