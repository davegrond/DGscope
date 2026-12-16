#!/usr/bin/env bash
# Exercise the CI policy without fetching, uploading or signing anything.
set -euo pipefail
tools=$(cd "$(dirname "$0")" && pwd)
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
cd "$tmp"
git init -q
git config core.autocrlf false
git config user.name test
git config user.email test@example.invalid
git commit -qm initial --allow-empty
export GITHUB_EVENT_NAME=push GITHUB_REF=refs/heads/smooth-nl BEFORE_SHA BASE_SHA

change() {
    BEFORE_SHA=$(git rev-parse HEAD)
    BASE_SHA=$BEFORE_SHA
    mkdir -p "$(dirname "$1")"
    echo update >> "$1"
    git add -- "$1"
    git commit -qm "${2:-change}"
}

expect() {
    local actual
    actual=$(bash "$tools/ci-targets.sh")
    if [[ $actual != "$(printf 'windows=%s\nandroid=%s' "$1" "$2")" ]]; then
        echo "Expected windows=$1 android=$2, got $actual" >&2
        exit 1
    fi
}

change README.md
expect false false
change release/2.18.md
expect false false
change ui/terminal.cpp
expect true false
change android/panel/Main.kt
expect false true
BEFORE_SHA=$(git rev-parse HEAD~2) expect true true
change android/shared/src/main/resources/dgscope-palettes.json
expect true true
change core/version.h
expect true true
change core/remoteapi.cpp 'DGscope-CI: release-prep'
expect false false
GITHUB_REF=refs/tags/release-2.18 expect true true
GITHUB_EVENT_NAME=pull_request expect true false
GITHUB_EVENT_NAME=workflow_dispatch expect true true
change .github/workflows/build.yml
expect true true
echo "PASS: platform selection and release gates"

# Replace backoff in the test only.
sleep() { :; }
export -f sleep
cat > fake-build <<'EOF'
echo attempt >> attempts
if [[ $1 == recover && $(wc -l < attempts) -ge 2 ]]; then exit 0; fi
if [[ $1 == compile ]]; then echo 'Compilation error'; else echo 'could not resolve plugin artifact'; fi
exit 17
EOF
for mode in recover compile outage; do
    : > attempts
    status=0
    bash "$tools/retry-download.sh" bash fake-build "$mode" >log 2>&1 || status=$?
    case $mode in
        recover) [[ $status == 0 && $(wc -l < attempts) == 2 ]] ;;
        compile) [[ $status == 17 && $(wc -l < attempts) == 1 ]] ;;
        outage)  [[ $status == 17 && $(wc -l < attempts) == 3 ]] ;;
    esac
done
echo "PASS: bounded download retries and immediate compiler failures"
