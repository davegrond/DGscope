#!/usr/bin/env bash
# Readme checks always run. A tag or manual run must build both packages.
set -euo pipefail

both() {
    printf 'windows=true\nandroid=true\n'
    exit 0
}

case "$GITHUB_EVENT_NAME:$GITHUB_REF" in
    push:refs/heads/smooth-nl|push:refs/heads/main) base=$BEFORE_SHA ;;
    pull_request:*) base=$BASE_SHA ;;
    *) both ;;
esac

# Only the publication sequence on smooth-nl defers compilation to the tag.
# PRs, normal commits and the tag itself never inherit this opt-in.
if [[ $GITHUB_EVENT_NAME == push && $GITHUB_REF == refs/heads/smooth-nl ]] &&
   git log -1 --format=%B | grep -Fx 'DGscope-CI: release-prep' >/dev/null; then
    printf 'windows=false\nandroid=false\n'
    exit 0
fi

# Compare the entire push (or the PR merge result against its base).
# Avoid fetching the repository's full screenshot history.
[[ $base =~ ^[0-9a-f]{40}$ && $base != 0000000000000000000000000000000000000000 ]] || both
git cat-file -e "$base^{commit}" 2>/dev/null ||
    git fetch --no-tags --depth=1 origin "$base" || both
files=$(mktemp)
trap 'rm -f "$files"' EXIT
git diff --no-renames --name-only -z "$base" HEAD > "$files" || both
windows=false
android=false
while IFS= read -r -d '' path; do
    case "$path" in
        *.md|docs/*|LICENSE|.github/ISSUE_TEMPLATE/*) ;;
        core/version.h|android/shared/src/main/resources/dgscope-palettes.json|.github/workflows/*|tools/ci-*.sh) both ;;
        android/*|tools/retry-download.sh) android=true ;;
        ui/*|core/*|tests/*|tools/*|Makefile|main.cpp|packaging/*) windows=true ;;
        *) both ;;
    esac
done < "$files"
printf 'windows=%s\nandroid=%s\n' "$windows" "$android"
