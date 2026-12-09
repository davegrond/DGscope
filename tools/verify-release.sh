#!/usr/bin/env bash
# Verify the published Windows release for one DGscope version.
#
#   make verify-release VERSION=1.0
#   bash tools/verify-release.sh 1.29
#
# This is an optional, on-demand check; `make publish` does not run it.
# It waits at most two minutes for <version>-windows to leave draft, then
# checks the target commit, asset name, state, size, build number and SHA-256.
# It downloads the executable once so the published digest is checked against
# real bytes. Set GH_TOKEN (or GITHUB_TOKEN) to avoid GitHub's anonymous rate
# limit. Requires curl, python 3 and sha256sum.
set -euo pipefail

ROOT=$(cd "$(dirname "$0")/.." && pwd)
cd "$ROOT"

RELEASE=${1:-}

usage() {
    cat <<'EOF'
usage: make verify-release VERSION=1.0
       bash tools/verify-release.sh 1.29
EOF
}

die() {
    echo "verify-release: $*" >&2
    exit 1
}

[ -n "$RELEASE" ] || {
    usage >&2
    exit 2
}
printf '%s\n' "$RELEASE" | grep -qE '^[0-9]+\.[0-9]+$' || die "version must look like 1.0"

command -v curl >/dev/null 2>&1 || die "curl is required"
PYTHON=$(command -v python3 || command -v python || true)
[ -n "$PYTHON" ] || die "python 3 is required"
command -v sha256sum >/dev/null 2>&1 || die "sha256sum is required"

# json_field FILE NAME: print one top-level field of a release document.
# Python's json module reads the document the same way jq does, without a
# separate tool to install on Windows.
json_field() {
    "$PYTHON" - "$1" "$2" <<'PY'
import json
import sys

try:
    with open(sys.argv[1], encoding="utf-8") as handle:
        document = json.load(handle)
except (OSError, ValueError):
    document = {}
value = document.get(sys.argv[2]) if isinstance(document, dict) else None
if value is None:
    value = ""
if isinstance(value, bool):
    print("true" if value else "false")
else:
    print(value)
PY
}

# json_asset FILE ASSET FIELD: print one field of the named release asset.
json_asset() {
    "$PYTHON" - "$1" "$2" "$3" <<'PY'
import json
import sys

try:
    with open(sys.argv[1], encoding="utf-8") as handle:
        document = json.load(handle)
except (OSError, ValueError):
    document = {}
for asset in document.get("assets") or []:
    if asset.get("name") == sys.argv[2]:
        value = asset.get(sys.argv[3])
        print("" if value is None else value)
        break
PY
}

REPO=${DGSCOPE_REPO:-davegrond/DGscope}
TAG="release-$RELEASE"
RELEASE_TAG="$RELEASE-windows"
ASSET="DGscope-$RELEASE-windows-x64.exe"
RELEASE_URL="https://github.com/$REPO/releases/tag/$RELEASE_TAG"
ACTIONS_URL="https://github.com/$REPO/actions"
API="https://api.github.com/repos/$REPO/releases/tags/$RELEASE_TAG"
TOKEN=${GH_TOKEN:-${GITHUB_TOKEN:-}}
if [ -z "$TOKEN" ] && command -v gh >/dev/null 2>&1; then
    TOKEN=$(gh auth token 2>/dev/null || true)
fi
AUTH=()
if [ -n "$TOKEN" ]; then
    AUTH=(-H "Authorization: Bearer $TOKEN")
fi

TAG_SHA=$(git rev-parse "$TAG^{commit}" 2>/dev/null) || die "local tag $TAG not found; fetch tags first"
VERSION=$(git show "$TAG:core/version.h" | sed -n 's/^#define ZOYI_GUI_VERSION "\(.*\)"/\1/p' | tr -d '\r')
[ -n "$VERSION" ] || die "cannot read the version from $TAG"

TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT HUP INT TERM

TIMEOUT=${VERIFY_TIMEOUT:-120}
INTERVAL=${VERIFY_INTERVAL:-15}
DEADLINE=$(( $(date +%s) + TIMEOUT ))
PUBLISHED=0

echo "verify-release: waiting for $RELEASE_TAG (up to $((TIMEOUT / 60)) minutes)"
while [ "$(date +%s)" -lt "$DEADLINE" ]; do
    CODE=$(curl -sS -o "$TMP/release.json" -w '%{http_code}' \
        -H 'Accept: application/vnd.github+json' ${AUTH[@]+"${AUTH[@]}"} "$API" || true)
    if [ "$CODE" = 200 ]; then
        DRAFT=$(json_field "$TMP/release.json" draft)
        if [ "$DRAFT" = false ]; then
            PUBLISHED=1
            break
        fi
        echo "verify-release: draft exists; waiting for it to be published"
    elif [ "$CODE" = 401 ] || [ "$CODE" = 403 ]; then
        echo "verify-release: GitHub refused the request (HTTP $CODE, anonymous rate limit?)" >&2
        echo "verify-release: set GH_TOKEN to check now, or inspect $RELEASE_URL" >&2
        exit 3
    elif [ "$CODE" != 404 ]; then
        echo "verify-release: GitHub API returned HTTP $CODE; retrying" >&2
    fi
    sleep "$INTERVAL"
done
[ "$PUBLISHED" = 1 ] || die "not published after $((TIMEOUT / 60)) minutes; check $RELEASE_URL"

TARGET=$(json_field "$TMP/release.json" target_commitish)
if [ "$TARGET" != "$TAG_SHA" ]; then
    TARGET_SHA=$(git rev-parse "$TARGET^{commit}" 2>/dev/null || true)
    [ "$TARGET_SHA" = "$TAG_SHA" ] || die "release targets $TARGET, expected $TAG_SHA"
fi

STATE=$(json_asset "$TMP/release.json" "$ASSET" state)
[ -n "$STATE" ] || die "release has no asset $ASSET"
[ "$STATE" = uploaded ] || die "$ASSET is in state $STATE"
SIZE=$(json_asset "$TMP/release.json" "$ASSET" size)
URL=$(json_asset "$TMP/release.json" "$ASSET" browser_download_url)
DIGEST=$(json_asset "$TMP/release.json" "$ASSET" digest)
DIGEST=${DIGEST#sha256:}
printf '%s\n' "$DIGEST" | grep -qE '^[0-9a-f]{64}$' || die "release has no SHA-256 digest for $ASSET"

BODY=$(json_field "$TMP/release.json" body)
printf '%s\n' "$BODY" | grep -Fq "Build: \`$VERSION\`" || die "release body does not name build $VERSION"
printf '%s\n' "$BODY" | grep -Fq "SHA-256: \`$DIGEST\`" || die "release body does not name the asset SHA-256"

echo "verify-release: downloading $ASSET"
curl -fsSL --retry 2 --connect-timeout 20 -o "$TMP/$ASSET" "$URL" || die "cannot download $URL"
ACTUAL=$(sha256sum "$TMP/$ASSET" | awk '{print $1}')
[ "$ACTUAL" = "$DIGEST" ] || die "downloaded SHA-256 $ACTUAL does not match $DIGEST"
BYTES=$(wc -c < "$TMP/$ASSET" | tr -d '[:space:]')
[ "$BYTES" = "$SIZE" ] || die "downloaded size $BYTES does not match $SIZE"

echo "release: $RELEASE_URL"
echo "exe:     $URL"
echo "version: $VERSION"
echo "sha256:  $DIGEST"
