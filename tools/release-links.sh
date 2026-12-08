#!/bin/sh
# Keep the README download links in step with a release.
#
# The download line at the top of README.md carries its version twice: in the
# visible label ("DGscope 1.0") and in the URL and asset name
# (".../1.0-windows/DGscope-1.0-windows-x64.exe"). Release preparation must
# move both together, or the GitHub front page advertises one build and links
# to another. Run:
#
#     make release-links VERSION=1.0
#
# --check (used by CI) fails when a hand-edited line has them out of step.
set -eu

cd "$(dirname "$0")/.."

readme=README.md

usage() {
    cat <<'EOF'
usage: tools/release-links.sh <major.minor>
       tools/release-links.sh --check

<major.minor>  rewrite the README download links to that release
--check        fail when a label and its URL name different versions
EOF
}

# Every version a line names, from both the label and the URLs.
line_versions() {
    printf '%s\n' "$1" |
        grep -oE 'DGscope [0-9]+\.[0-9]+|[0-9]+\.[0-9]+-windows' |
        sed -E 's/^DGscope //; s/-windows$//'
}

check_file() {
    file=$1
    expected=${2:-}
    found=0
    status=0
    version=
    while IFS= read -r line; do
        case $line in
            *releases/download/*) ;;
            *) continue ;;
        esac
        found=$((found + 1))
        labels=$(printf '%s\n' "$line" | grep -oE 'DGscope [0-9]+\.[0-9]+' | sed 's/^DGscope //')
        urls=$(printf '%s\n' "$line" | grep -oE '[0-9]+\.[0-9]+-windows' | sed 's/-windows$//')
        versions=$(line_versions "$line" | sort -u)
        count=$(printf '%s\n' "$versions" | grep -c . || true)
        if [ -z "$labels" ] || [ -z "$urls" ] || [ "$count" -ne 1 ]; then
            echo "release-links: a download line does not name one version consistently:" >&2
            printf '  %s\n' "$line" >&2
            status=1
            continue
        fi
        version=$versions
        if [ -n "$expected" ] && [ "$version" != "$expected" ]; then
            echo "release-links: download line names DGscope $version, expected DGscope $expected" >&2
            printf '  %s\n' "$line" >&2
            status=1
        fi
    done < "$file"
    if [ "$found" -eq 0 ]; then
        echo "release-links: no download links found in $file" >&2
        return 1
    fi
    if [ "$status" -eq 0 ]; then
        echo "release-links: $file names DGscope $version in its label and its URLs"
    fi
    return "$status"
}

update() {
    version=$1
    if ! printf '%s\n' "$version" | grep -qE '^[0-9]+\.[0-9]+$'; then
        echo "release-links: expected a version like 1.0, got '$version'" >&2
        exit 2
    fi
    if ! grep -q "releases/download/" "$readme"; then
        echo "release-links: no download links found in $readme" >&2
        exit 1
    fi

    tmp=$(mktemp) || exit 1
    trap 'rm -f "$tmp"' EXIT HUP INT TERM
    # Preserve the file's line endings: sed keeps the CR of a CRLF line.
    addr='releases\/download\/'
    sed -E "/$addr/ s/DGscope [0-9]+\.[0-9]+/DGscope $version/g; /$addr/ s/[0-9]+\.[0-9]+-windows/$version-windows/g" \
        "$readme" > "$tmp"

    check_file "$tmp" "$version" || {
        echo "release-links: refusing to write an inconsistent $readme" >&2
        exit 1
    }
    cat "$tmp" > "$readme"
    echo "release-links: $readme now points at DGscope $version"
}

case ${1:-} in
    '')
        usage >&2
        exit 2
        ;;
    -h|--help)
        usage
        ;;
    --check)
        check_file "$readme"
        ;;
    -*)
        echo "release-links: unknown option '$1'" >&2
        usage >&2
        exit 2
        ;;
    *)
        update "$1"
        ;;
esac
