#!/usr/bin/env bash
# Opens an issue when a release went out without its Arch or Manjaro package, whose builds do not
# hold a release back, naming the package and linking the run whose build failed. DIRECTORY holds
# the files the release published. Needs gh with GH_TOKEN, and GITHUB_REPOSITORY.
#
#   core/tooling/arch-missing.sh dist v0.9.2 https://github.com/.../actions/runs/123
set -euo pipefail

root="$PWD"
[ -f "$root/CMakeLists.txt" ] || { echo "$(basename "$0"): run this from the app's root" >&2; exit 1; }
usage="usage: arch-missing.sh DIRECTORY TAG RUN_URL"
dir="${1:?$usage}"
tag="${2:?$usage}"
run="${3:?$usage}"
app="$(sed -n 's/^project(\([a-z0-9-]*\).*/\1/p' "$root/CMakeLists.txt" | head -1)"

shopt -s nullglob
arch=("$dir/$app"-[0-9]*.pkg.tar.zst)
manjaro=("$dir/$app"-manjaro-*.pkg.tar.zst)
missing=()
[ ${#arch[@]} -gt 0 ] || missing+=(Arch)
[ ${#manjaro[@]} -gt 0 ] || missing+=(Manjaro)
[ ${#missing[@]} -gt 0 ] || exit 0
what="${missing[0]} package"
[ ${#missing[@]} -eq 1 ] || what="Arch and Manjaro packages"
# Labelled for packaging where the repository has the label.
labels=()
gh label list --repo "$GITHUB_REPOSITORY" --search area:packaging --json name -q '.[].name' |
    grep -qx area:packaging && labels=(--label area:packaging)
gh issue create --repo "$GITHUB_REPOSITORY" "${labels[@]}" \
    --title "Add the $what to $tag" \
    --body "$tag went out without the $what, as the build failed: $run

Once the build is fixed, run \"Add Arch packages to a release\" (arch-add.yml) for $tag."
