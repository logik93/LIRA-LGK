#!/bin/bash
# Publish only complete releases. Run from the repository root.
set -euo pipefail
version=${1:?version}
dir=${2:?package directory}
notes=${3:?English release notes}
repo=logik93/LIRA-LGK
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
done
cp "$notes" "$tmp/notes"
git tag "v$version"
cd "$tmp"
sha256sum *.zip > SHA256SUMS.txt
export GIT_INDEX_FILE="$tmp/packages.index"
git add -f -- *.zip SHA256SUMS.txt
tree=$(git write-tree --prefix="$(git rev-parse --show-prefix)")
packages=$(git commit-tree "$tree" -m "LYRA-LGK $version VST3 and CLAP")
unset GIT_INDEX_FILE
git push --atomic origin HEAD:refs/heads/master "refs/tags/v$version" "$packages:refs/heads/downloads-v$version"
base="https://raw.githubusercontent.com/$repo/$packages"
echo '## VST3 + CLAP downloads' > release.md
echo >> release.md
for file in *.zip SHA256SUMS.txt; do
    curl -fsSL --retry 3 "$base/$file" -o "check/$file"
    echo "- [$file]($base/$file)" >> release.md
done
cmp SHA256SUMS.txt check/SHA256SUMS.txt
(cd check && sha256sum -c SHA256SUMS.txt)
echo >> release.md
cat notes >> release.md
gh release create "v$version" -R "$repo" --verify-tag --title "LYRA-LGK $version · wavelogik" --notes-file release.md
