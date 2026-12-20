"""Decode the private PKCS12 input on the runner without logging its contents."""
import base64
import binascii
import os
from pathlib import Path


def decode(text: str) -> bytes:
    data = ''.join(c for c in text if not c.isspace() and c not in '\ufeff\u200b')
    if not data:
        raise ValueError("ST_KEYSTORE_B64 is empty")
    if len(data) < 256:
        raise ValueError("ST_KEYSTORE_B64 is too short for a signing key. Copy the full Base64 content.")
    try:
        decoded = base64.b64decode(data, validate=True)
    except (ValueError, binascii.Error):
        raise ValueError("ST_KEYSTORE_B64 must contain only the complete Base64 text of the PKCS12 file") from None
    if not decoded.startswith(b'\x30') or len(decoded) < 256:
        raise ValueError("ST_KEYSTORE_B64 does not contain a binary PKCS12 sequence")
    return decoded


if __name__ == '__main__':
    os.umask(0o077)
    try:
        payload = decode(os.environ['ST_KEYSTORE_B64'])
    except ValueError as exc:
        raise SystemExit(str(exc)) from None
    with Path(os.environ['ST_KEYSTORE']).open('xb') as out:
        out.write(payload)
