#!/usr/bin/env python3
"""Preflight for accidental credential inclusion, unsafe paths and broken documentation links."""
from pathlib import Path
import re, subprocess, zipfile
tracked = subprocess.check_output(["git","ls-files","-z"]).decode().split("\0")[:-1]
sensitive = re.compile(r"(?:\.p12|\.jks|\.pem|\.pass|\.keystore|\.env|local\.properties)$",re.I)
secret = re.compile(rb"-----BEGIN (?:RSA |EC )?PRIVATE KEY-----|gh[pousr]_[0-9A-Za-z]{30,}|github_pat_[A-Za-z0-9_]{60,}|AIza[A-Za-z0-9_-]{34,}")
issues = []
def audit(path,data):
    if sensitive.search(path) or secret.search(data):
        issues.append(path)
for filename in tracked:
    p = Path(filename)
    if p.is_symlink() or not p.is_file():
        issues.append(filename)
        continue
    data = p.read_bytes()
    audit(filename,data)
    if p.suffix=='.apk':
        with zipfile.ZipFile(p) as package:
            for name in package.namelist():
                audit(name,package.read(name))
    if p.suffix=='.md' and 'assets' not in p.parts:
        for link in re.findall(r'\]\(([^ )]+)',data.decode()):
            if not link.startswith(('https://','http://','#')):
                path = (p.parent / link.split('#')[0].split('?')[0]).resolve()
                if not path.is_relative_to(Path.cwd()) or not path.exists():
                    issues.append(f"{filename} -> {link}")
if issues:
    raise SystemExit('Check before distribution\n'+'\n'.join(issues))
print(f"Checked {len(tracked)} paths, APK contents and Markdown links")
