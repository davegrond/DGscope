#!/usr/bin/env bash
# Verify the published Windows release for one DGscope version.
#
#   make verify-release VERSION=1.0
#   bash tools/verify-release.sh 1.29
#   bash tools/verify-release.sh 1.29 --keep build/local
#
# This is an optional, on-demand check; `make publish` does not run it.
# It waits at most two minutes for <version>-windows to leave draft, then
# checks the target commit, the asset names, state, size, build number and the
# SHA-256 of the Windows executable and the Android APK: the wide APK from
# 1.15, the panel APK from 1.37 and only the panel APK from 1.40. It downloads
# them so the published digests are checked against real bytes. Set GH_TOKEN
# (or GITHUB_TOKEN) to avoid GitHub's anonymous rate limit. Requires curl, python 3 and sha256sum.
#
# --keep DIR copies the checked files into DIR with their release names,
# so the EXE can be started from this checkout. The copy happens only
# after the size and SHA-256 match, so DIR never holds a bad file.
set -euo pipefail

ROOT=$(cd "$(dirname "$0")/.." && pwd)
cd "$ROOT"

RELEASE=${1:-}
KEEP=

usage() {
    cat <<'EOF'
usage: make verify-release VERSION=1.0
       bash tools/verify-release.sh 1.29 [--keep DIR]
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
shift || true
while [ $# -gt 0 ]; do
    case $1 in
    --keep)
        KEEP=${2:-}
        [ -n "$KEEP" ] || die "--keep needs a folder"
        shift 2
        ;;
    *)
        usage >&2
        exit 2
        ;;
    esac
done
printf '%s\n' "$RELEASE" | grep -qE '^[0-9]+\.[0-9]+$' || die "version must look like 1.0"

command -v curl >/dev/null 2>&1 || die "curl is required"
PYTHON=$(command -v python3 || command -v python || true)
[ -n "$PYTHON" ] || die "python 3 is required"
# The release notes use characters such as the delta sign; a Windows console
# defaults to a legacy code page that cannot print them.
export PYTHONIOENCODING=utf-8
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

# version_ge A B: true when A is the same as or newer than B.
version_ge() {
    [ "$1" = "$2" ] && return 0
    [ "$(printf '%s\n%s\n' "$1" "$2" | sort -V | head -1)" = "$2" ]
}

BODY=$(json_field "$TMP/release.json" body)
printf '%s\n' "$BODY" | grep -Fq "Build: \`$VERSION\`" || die "release body does not name build $VERSION"

# check_asset NAME DOWNLOAD: the asset is uploaded, its digest matches the
# body, and (when DOWNLOAD is 1) the downloaded bytes match size and digest.
check_asset() {
    asset=$1
    download=$2
    state=$(json_asset "$TMP/release.json" "$asset" state)
    [ -n "$state" ] || die "release has no asset $asset"
    [ "$state" = uploaded ] || die "$asset is in state $state"
    size=$(json_asset "$TMP/release.json" "$asset" size)
    url=$(json_asset "$TMP/release.json" "$asset" browser_download_url)
    digest=$(json_asset "$TMP/release.json" "$asset" digest)
    digest=${digest#sha256:}
    printf '%s\n' "$digest" | grep -qE '^[0-9a-f]{64}$' || die "release has no SHA-256 digest for $asset"
    printf '%s\n' "$BODY" | grep -Fq "SHA-256: \`$digest\`" \
        || die "release body does not name the SHA-256 of $asset"
    if [ "$download" = 1 ]; then
        echo "verify-release: downloading $asset"
        curl -fsSL --retry 2 --connect-timeout 20 -o "$TMP/$asset" "$url" || die "cannot download $url"
        actual=$(sha256sum "$TMP/$asset" | awk '{print $1}')
        [ "$actual" = "$digest" ] || die "downloaded SHA-256 $actual does not match $digest"
        bytes=$(wc -c < "$TMP/$asset" | tr -d '[:space:]')
        [ "$bytes" = "$size" ] || die "downloaded size $bytes does not match $size"
    fi
    ASSET_URL=$url
    ASSET_SHA=$digest
}

check_asset "$ASSET" 1
exe_url=$ASSET_URL
exe_sha=$ASSET_SHA

apk="DGscope-$RELEASE-android.apk"
apk_url=
apk_sha=
panel="DGscope-$RELEASE-android-panel.apk"
panel_url=
panel_sha=
if version_ge "$RELEASE" 1.40; then
    # One phone app from 1.40: the panel APK replaced the wide APK.
    check_asset "$panel" 1
    panel_url=$ASSET_URL
    panel_sha=$ASSET_SHA
elif version_ge "$RELEASE" 1.15; then
    check_asset "$apk" 1
    apk_url=$ASSET_URL
    apk_sha=$ASSET_SHA
    if version_ge "$RELEASE" 1.37; then
        check_asset "$panel" 1
        panel_url=$ASSET_URL
        panel_sha=$ASSET_SHA
    fi
else
    echo "verify-release: $RELEASE has no Android app yet; the APK is not checked"
fi

echo "release: $RELEASE_URL"
echo "exe:     $exe_url"
if [ -n "$apk_url" ]; then
    echo "apk:     $apk_url"
fi
if [ -n "$panel_url" ]; then
    echo "panel:   $panel_url"
fi
echo "version: $VERSION"
echo "sha256:  $exe_sha"
if [ -n "$apk_sha" ]; then
    echo "apk sha: $apk_sha"
fi
if [ -n "$panel_sha" ]; then
    echo "panel sha: $panel_sha"
fi

if [ -n "$KEEP" ]; then
    mkdir -p "$KEEP"
    cp "$TMP/$ASSET" "$KEEP/$ASSET"
    chmod +x "$KEEP/$ASSET" 2>/dev/null || true
    echo "local:   $KEEP/$ASSET"
    if [ -n "$apk_url" ]; then
        cp "$TMP/$apk" "$KEEP/$apk"
        echo "local:   $KEEP/$apk"
    fi
    if [ -n "$panel_url" ]; then
        cp "$TMP/$panel" "$KEEP/$panel"
        echo "local:   $KEEP/$panel"
    fi
fi
