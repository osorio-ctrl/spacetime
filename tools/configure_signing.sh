#!/usr/bin/env bash
# Run once, as repository owner, from a machine with the private signing files.
# Only the two encrypted Actions secrets go to GitHub. Never commit these files.
set -euo pipefail
set +x
keys="${1:?Pass the private directory containing spacetime.p12 and store.pass}"
repo=osorio-ctrl/spacetime
[[ -r "$keys/spacetime.p12" && -r "$keys/store.pass" ]]
if [[ $(gh api user --jq .login) != osorio-ctrl ]]; then
    echo "Use the repository owner's GitHub session" >&2
    exit 1
fi
gh api "repos/$repo/actions/secrets/public-key" --silent
expected=ff7a15b160cea500829624b62cba3592ba757102d54499d1739c6a0ca85b8a2f
actual=$(keytool -exportcert -alias spacetime -storetype PKCS12 -keystore "$keys/spacetime.p12" \
    -storepass:file "$keys/store.pass" | sha256sum | cut -d' ' -f1)
if [[ "$actual" != "$expected" ]]; then
    echo 'This certificate cannot update the original SPACETIME package.' >&2
    exit 1
fi
gh secret set ST_STORE_PASSWORD --repo "$repo" < "$keys/store.pass"
base64 < "$keys/spacetime.p12" | tr -d '\n' | gh secret set ST_KEYSTORE_B64 --repo "$repo"
echo 'Signing configured. Run Android ARM64 from Actions or push to main.'
