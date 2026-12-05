#!/bin/sh
# Keep the README download links in step with a beta release.
#
# The download line at the top of README.md carries its version twice: in the
# visible labels ("Beta 1.16") and in the URLs and asset names
# (".../beta-1.16-windows/..."). Release preparation must move both together,
# or the GitHub front page advertises one build and links to another. Run:
#
#     make release-links BETA=1.16
#
# --check (used by CI) fails when a hand-edited line has them out of step.
set -eu

cd "$(dirname "$0")/.."

readme=README.md
download=releases/download/beta-

usage() {
    cat <<'EOF'
usage: tools/release-links.sh <major.minor>
       tools/release-links.sh --check

<major.minor>  rewrite the README download links to that beta
--check        fail when a label and its URL name different versions
EOF
}

# Every version a line names, from both the labels and the URLs.
line_versions() {
    printf '%s\n' "$1" |
        grep -oE 'Beta [0-9]+\.[0-9]+|beta-[0-9]+\.[0-9]+' |
        sed -E 's/^Beta //; s/^beta-//'
}

check_file() {
    file=$1
    expected=${2:-}
    found=0
    status=0
    version=
    while IFS= read -r line; do
        case $line in
            *"$download"*) ;;
            *) continue ;;
        esac
        found=$((found + 1))
        labels=$(printf '%s\n' "$line" | grep -oE 'Beta [0-9]+\.[0-9]+' | sed 's/^Beta //')
        urls=$(printf '%s\n' "$line" | grep -oE 'beta-[0-9]+\.[0-9]+' | sed 's/^beta-//')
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
            echo "release-links: download line names Beta $version, expected Beta $expected" >&2
            printf '  %s\n' "$line" >&2
            status=1
        fi
    done < "$file"
    if [ "$found" -eq 0 ]; then
        echo "release-links: no download links found in $file" >&2
        return 1
    fi
    if [ "$status" -eq 0 ]; then
        echo "release-links: $file names Beta $version in its labels and its URLs"
    fi
    return "$status"
}

update() {
    version=$1
    if ! printf '%s\n' "$version" | grep -qE '^[0-9]+\.[0-9]+$'; then
        echo "release-links: expected a version like 1.16, got '$version'" >&2
        exit 2
    fi
    if ! grep -q "$download" "$readme"; then
        echo "release-links: no download links found in $readme" >&2
        exit 1
    fi

    tmp=$(mktemp) || exit 1
    trap 'rm -f "$tmp"' EXIT HUP INT TERM
    # Preserve the file's line endings: sed keeps the CR of a CRLF line.
    addr=$(printf '%s' "$download" | sed 's|/|\\/|g')
    sed -E "/$addr/ s/Beta [0-9]+\.[0-9]+/Beta $version/g; /$addr/ s/beta-[0-9]+\.[0-9]+/beta-$version/g" \
        "$readme" > "$tmp"

    check_file "$tmp" "$version" || {
        echo "release-links: refusing to write an inconsistent $readme" >&2
        exit 1
    }
    cat "$tmp" > "$readme"
    echo "release-links: $readme now points at Beta $version"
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
