#!/bin/bash
#
# Signs a macOS disk image (.dmg) with a Developer ID certificate, sends it to be notarized by
# Apple, and staples the notarization ticket to it. The app inside the disk image must already
# be signed with the same certificate, with the hardened runtime and a secure timestamp
# (otherwise the notarization is rejected).

set -euo pipefail

show_help()
{
    cat <<HELP
$0 --identity=<IDENTITY> [NOTARIZATION OPTIONS] <FILE.dmg>

Options:
  --identity=<IDENTITY>        Name or SHA-1 hash of the "Developer ID Application" certificate
                               to sign the disk image with (see: security find-identity -v)
  --notary-profile=<NAME>      Notarize using credentials stored with
                               "xcrun notarytool store-credentials <NAME>"
  --notary-key=<FILE.p8>       Notarize using an App Store Connect API key: the key file,
  --notary-key-id=<ID>         the key ID,
  --notary-issuer=<ID>         and the issuer ID
  --skip-notarize              Only sign the disk image (the app is not accepted by Gatekeeper
                               without notarization, and the identity can be "-" to sign ad hoc)
HELP
}

IDENTITY=""
NOTARY_PROFILE=""
NOTARY_KEY=""
NOTARY_KEY_ID=""
NOTARY_ISSUER=""
SKIP_NOTARIZE=0
DMG=""

while [ $# -gt 0 ]; do
    case "$1" in
        --help)
            show_help
            exit 0
            ;;
        --identity=*)
            IDENTITY="${1#*=}"
            ;;
        --notary-profile=*)
            NOTARY_PROFILE="${1#*=}"
            ;;
        --notary-key=*)
            NOTARY_KEY="${1#*=}"
            ;;
        --notary-key-id=*)
            NOTARY_KEY_ID="${1#*=}"
            ;;
        --notary-issuer=*)
            NOTARY_ISSUER="${1#*=}"
            ;;
        --skip-notarize)
            SKIP_NOTARIZE=1
            ;;
        -*)
            echo "Invalid option: $1"
            show_help
            exit 2
            ;;
        *)
            if [ -n "$DMG" ]; then
                echo "Only one disk image can be given"
                exit 2
            fi
            DMG="$1"
            ;;
    esac
    shift
done

if [ -z "$IDENTITY" ] || [ -z "$DMG" ]; then
    show_help
    exit 2
fi
if [ ! -f "$DMG" ]; then
    echo "error: $DMG does not exist"
    exit 1
fi

notary_args=()
if [ "$SKIP_NOTARIZE" -eq 0 ]; then
    if [ -n "$NOTARY_PROFILE" ]; then
        notary_args=(--keychain-profile "$NOTARY_PROFILE")
    elif [ -n "$NOTARY_KEY" ] && [ -n "$NOTARY_KEY_ID" ] && [ -n "$NOTARY_ISSUER" ]; then
        notary_args=(--key "$NOTARY_KEY" --key-id "$NOTARY_KEY_ID" --issuer "$NOTARY_ISSUER")
    else
        echo "error: give --notary-profile, or --notary-key, --notary-key-id and --notary-issuer"
        echo "(or --skip-notarize to only sign the disk image)"
        exit 2
    fi
fi

echo "=== Signing $DMG"
codesign --force --sign "$IDENTITY" --timestamp "$DMG"
codesign --verify --verbose=2 "$DMG"

if [ "$SKIP_NOTARIZE" -eq 1 ]; then
    echo "=== Done: signed, not notarized"
    exit 0
fi

echo "=== Notarizing $DMG (this can take a few minutes)"
# notarytool can exit with success when the notarization is rejected: check the status
output=$(xcrun notarytool submit "$DMG" "${notary_args[@]}" --wait 2>&1) || true
echo "$output"
if ! echo "$output" | grep -q "status: Accepted"; then
    echo "error: the notarization was not accepted"
    submission_id=$(echo "$output" | sed -nE 's/^[[:space:]]*id: ([0-9a-f-]+).*/\1/p' | head -1)
    if [ -n "$submission_id" ]; then
        echo "=== Log of the notarization $submission_id"
        xcrun notarytool log "$submission_id" "${notary_args[@]}" || true
    fi
    exit 1
fi

echo "=== Stapling the ticket to $DMG"
xcrun stapler staple "$DMG"
xcrun stapler validate "$DMG"
echo "=== Done: signed, notarized and stapled"
