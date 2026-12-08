#!/usr/bin/env bash
# Prepare one DGscope release and let the tag workflow publish it.
#
#   make release VERSION=1.17
#   bash tools/release.sh 1.17 --yes
#
# The steps are deliberately the same every round:
#   1. preflight the current build, tests, version and README links
#   2. bump the build number in core/version.h
#   3. point the README download links at 1.17-windows
#   4. regenerate the front-page screenshots from a simulated meter state
#   5. prepend the highlights from release/1.17.md to CHANGELOG.md
#   6. commit, tag release-1.17, push branch and tag
#   7. restore the prepared files if a step before the commit fails
#
# The tag workflow (.github/workflows/build.yml) builds the Windows package and
# creates 1.17-windows with its asset, body and checksum.
#
# Run from the UCRT64 shell so make/g++ and the static Qt kit are on PATH.
set -euo pipefail

ROOT=$(cd "$(dirname "$0")/.." && pwd)
cd "$ROOT"

RELEASE=
NOTES=
DO_BUILD=1
DO_SCREENSHOTS=1
DO_PUSH=1
DRY_RUN=0
ASSUME_YES=0
MUTATED=0
COMMITTED=0

usage() {
    cat <<'EOF'
usage: make release VERSION=1.17
       bash tools/release.sh 1.17 [options]

Options:
  --notes FILE        release highlights (default: release/<version>.md)
  --no-build          skip preflight build/tests, build and screenshots
  --no-screenshots    keep the screenshots already in docs/beta
  --no-push           prepare and commit locally, but do not push
  --dry-run           print the plan and exit before changing anything
  --yes               do not ask before pushing
  -h, --help          show this text
EOF
}

die() {
    echo "release: $*" >&2
    exit 1
}

restore() {
    status=$?
    if [ "$MUTATED" = 1 ] && [ "$COMMITTED" = 0 ]; then
        git reset --quiet 2>/dev/null || true
        git checkout -- core/version.h README.md CHANGELOG.md docs/beta 2>/dev/null || true
        echo "release: restored the version, README, changelog and screenshots after the failed attempt" >&2
    fi
    exit "$status"
}
trap restore EXIT

while [ $# -gt 0 ]; do
    case $1 in
    --notes)
        [ $# -ge 2 ] || die "--notes needs a file"
        NOTES=$2
        shift 2
        ;;
    --no-build)
        DO_BUILD=0
        DO_SCREENSHOTS=0
        shift
        ;;
    --no-screenshots)
        DO_SCREENSHOTS=0
        shift
        ;;
    --no-push)
        DO_PUSH=0
        shift
        ;;
    --dry-run)
        DRY_RUN=1
        shift
        ;;
    --yes)
        ASSUME_YES=1
        shift
        ;;
    -h | --help)
        usage
        exit 0
        ;;
    -*)
        die "unknown option $1"
        ;;
    *)
        [ -z "$RELEASE" ] || die "give exactly one version number"
        RELEASE=$1
        shift
        ;;
    esac
done

[ -n "$RELEASE" ] || {
    usage >&2
    exit 2
}
printf '%s\n' "$RELEASE" | grep -qE '^[0-9]+\.[0-9]+$' || die "version must look like 1.0"
[ -n "$NOTES" ] || NOTES="release/$RELEASE.md"
[ -f "$NOTES" ] && [ -s "$NOTES" ] || die "write the release highlights in $NOTES first"

[ -z "$(git status --porcelain)" ] || die "the working tree is not clean"
[ "$(git branch --show-current)" = smooth-nl ] || die "run this on smooth-nl"
git fetch fork --quiet
[ "$(git rev-parse HEAD)" = "$(git rev-parse fork/smooth-nl)" ] \
    || die "smooth-nl is not in sync with fork/smooth-nl"
if git ls-remote --exit-code --tags fork "refs/tags/release-$RELEASE" >/dev/null 2>&1; then
    die "tag release-$RELEASE already exists"
fi
if git ls-remote --exit-code --tags fork "refs/tags/$RELEASE-windows" >/dev/null 2>&1; then
    die "release $RELEASE-windows already exists"
fi

VERSION=$(sed -n 's/^#define ZOYI_GUI_VERSION "\(.*\)"/\1/p' core/version.h | tr -d '\r')
[ -n "$VERSION" ] || die "cannot read the version from core/version.h"
BUILD=${VERSION##*.}
NEW_BUILD=$((BUILD + 1))
NEW_VERSION="$RELEASE.0+release.$NEW_BUILD" # the app string follows the public line

echo "DGscope $RELEASE"
echo "  version:   $VERSION -> $NEW_VERSION"
echo "  notes:     $NOTES"
echo "  build:     $([ "$DO_BUILD" = 1 ] && echo yes || echo no)"
echo "  shots:     $([ "$DO_SCREENSHOTS" = 1 ] && echo yes || echo no)"
echo "  push:      $([ "$DO_PUSH" = 1 ] && echo yes || echo no)"
if [ "$DRY_RUN" = 1 ]; then
    echo "dry run: nothing changed"
    exit 0
fi

if [ "$DO_BUILD" = 1 ]; then
    echo "release: preflight build and tests"
    make -j4 test
fi
sh tools/check-version.sh
sh tools/release-links.sh --check

MUTATED=1
sed -i "s/^#define ZOYI_GUI_VERSION \".*\"/#define ZOYI_GUI_VERSION \"$NEW_VERSION\"/" core/version.h
sed -i "s/^#define DGSCOPE_VERSION \".*\"/#define DGSCOPE_VERSION \"$RELEASE\"/" core/version.h
sed -i "s/^#define DGSCOPE_BUILD [0-9][0-9]*/#define DGSCOPE_BUILD $NEW_BUILD/" core/version.h
sh tools/check-version.sh --version "$RELEASE"
sh tools/release-links.sh "$RELEASE"

# Build after the bump so the screenshots show the version being released.
if [ "$DO_BUILD" = 1 ]; then
    make -j4
    make test
fi
if [ "$DO_SCREENSHOTS" = 1 ]; then
    make screenshots
fi

ENTRY=$(mktemp)
{
    echo "## DGscope $RELEASE – $(date +%F)"
    echo
    sed -e 's/[[:space:]]*$//' "$NOTES"
    echo
} >"$ENTRY"
if [ -f CHANGELOG.md ]; then
    TMP=$(mktemp)
    {
        sed -n '1,2p' CHANGELOG.md
        cat "$ENTRY"
        sed -n '3,$p' CHANGELOG.md
    } >"$TMP"
    mv "$TMP" CHANGELOG.md
else
    {
        echo "# Changelog"
        echo
        cat "$ENTRY"
    } >CHANGELOG.md
fi
rm -f "$ENTRY"

git add -A
git commit -m "$(cat <<EOF
Prepare DGscope $RELEASE downloads

Version $NEW_VERSION, README links, refreshed screenshots and changelog for
the DGscope $RELEASE release. The release-$RELEASE tag lets CI build, verify
and publish the Windows 10/11 package.
EOF
)"
COMMITTED=1
if ! git tag -a "release-$RELEASE" -m "DGscope $RELEASE"; then
    die "commit is kept; remove the stale tag release-$RELEASE or choose a new version"
fi

if [ "$DO_PUSH" = 0 ]; then
    echo "prepared locally; push smooth-nl and release-$RELEASE to publish"
    exit 0
fi
if [ "$ASSUME_YES" = 0 ] && [ -t 0 ]; then
    read -r -p "Push smooth-nl and release-$RELEASE? [y/N] " answer
    case $answer in
    y | Y | yes | YES) ;;
    *) die "not pushed" ;;
    esac
fi

if ! git push fork smooth-nl; then
    die "commit and tag are kept; retry git push fork smooth-nl and git push fork release-$RELEASE"
fi
if ! git push fork "release-$RELEASE"; then
    die "commit and tag are kept; retry git push fork release-$RELEASE"
fi
echo
echo "Pushed. The tag workflow verifies the draft and publishes:"
echo "  https://github.com/davegrond/DGscope/releases/tag/$RELEASE-windows"
echo "  https://github.com/davegrond/DGscope/actions"
echo "A fresh-download check is optional: make verify-release VERSION=$RELEASE"
echo
echo "Verify with: make verify-release VERSION=$RELEASE"
