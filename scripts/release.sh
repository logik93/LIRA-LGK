#!/bin/bash
# Publish only complete releases. Run from the repository root.
set -euo pipefail
version=${1:?version}
dir=${2:?package directory}
notes=${3:?English release notes}
repo=logik93/LYRA-LGK
[[ $version =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]]
grep -Fq "d_version(${version//./,})" Plugin.cpp
test -z "$(git status --porcelain)"
make test
tmp=$(mktemp -d "$PWD/build/release.XXXXXXXX")
mkdir "$tmp/check"
for target in Windows-x64 Windows-ARM64 Linux-x64 Linux-ARM64 macOS-universal; do
    file="LYRA-LGK-$version-$target.zip"
    cp "$dir/$file" "$tmp/"
    unzip -tq "$tmp/$file"
    unzip -Z1 "$tmp/$file" > "$tmp/list"
    for format in vst3 clap; do
        grep -Eq "^LYRA-LGK[.]$format(/Contents/.*LYRA-LGK([.](so|vst3))?)?$" "$tmp/list"
    done
    grep -Fxq README.md "$tmp/list"
    grep -Fxq docs/LYRA-LGK-Manual.pdf "$tmp/list"
    grep -Fxq LICENSE "$tmp/list"
    for license in licenses/*; do grep -Fxq "$license" "$tmp/list"; done
done
cp "$notes" "$tmp/notes"
if [[ ${API_RELEASE:-0} == 1 ]]; then
    test "$(gh api "repos/$repo/commits/master" --jq .sha)" = "$(git rev-parse HEAD)"
    gh api "repos/$repo/git/refs" -f ref="refs/tags/v$version" -f sha="$(git rev-parse HEAD)" >/dev/null
else
    git push --atomic origin HEAD:refs/heads/master "HEAD:refs/tags/v$version"
fi
helper=$PWD/scripts/github.py
cd "$tmp"
sha256sum *.zip > SHA256SUMS.txt
tag=v$version
gh release create "$tag" -R "$repo" --draft --verify-tag --title "LYRA-LGK $version · wavelogik" --notes-file notes
if gh release upload "$tag" -R "$repo" SHA256SUMS.txt && gh release upload "$tag" -R "$repo" *.zip; then
    gh release download "$tag" -R "$repo" -D check
    base="https://github.com/$repo/releases/download/$tag"
else
    packages=$(python3 "$helper" "$version")
    base="https://raw.githubusercontent.com/$repo/$packages"
    for file in *.zip SHA256SUMS.txt; do
        curl -fsSL --retry 4 --retry-all-errors "$base/$file" -o "check/$file"
    done
    # Keep a failed upload from appearing alongside the complete tagged set.
    for file in $(gh release view "$tag" -R "$repo" --json assets --jq '.assets[].name'); do
        gh release delete-asset "$tag" "$file" -R "$repo" -y
    done
fi
cmp SHA256SUMS.txt check/SHA256SUMS.txt
(cd check && sha256sum -c SHA256SUMS.txt)
{
    echo '## VST3 + CLAP downloads'
    echo
    for file in *.zip SHA256SUMS.txt; do echo "- [$file]($base/$file)"; done
    echo
    cat notes
} > release.md
gh release edit "$tag" -R "$repo" --notes-file release.md --draft=false --latest
