#!/usr/bin/env bash
# Builds an app's Arch package, as root in an Arch or Manjaro container, from its release tarball,
# <app>-<version>.tar.xz, in the app's root. The PKGBUILDs in packaging/arch/ are copied to aur/
# with the version and the tarball's checksum filled in, each with its .SRCINFO, for the AUR. The
# app's own is built, and the package goes in pkg/, as <app>-manjaro-* when built on Manjaro, whose
# libraries lag Arch's. Any other, built from git, only fetches its sources and runs prepare() and
# pkgver(), so a mistake in them does not reach the AUR. Variables named for the app, such as
# JOT_GOOGLE_CLIENT_ID, reach the build; "release" builds with link-time optimization.
#
#   core/tooling/arch-package.sh 0.9.2 arch release
#   core/tooling/arch-package.sh 0.9.2 manjaro
set -euo pipefail

# Run from the app's root, where CI runs it; core sits in core/ beside the app's files.
root="$PWD"
[ -f "$root/CMakeLists.txt" ] || { echo "$(basename "$0"): run this from the app's root" >&2; exit 1; }
usage="usage: arch-package.sh VERSION arch|manjaro [release]"
version="${1:?$usage}"
flavor="${2:?$usage}"
release="${3:-}"
case "$flavor" in
    arch | manjaro) ;;
    *) echo "$usage" >&2; exit 1 ;;
esac
app="$(sed -n 's/^project(\([a-z0-9-]*\).*/\1/p' "$root/CMakeLists.txt" | head -1)"
tarball="$root/$app-$version.tar.xz"
[ -f "$tarball" ] || { echo "arch-package.sh: no $app-$version.tar.xz" >&2; exit 1; }

pacman -Syu --noconfirm --needed base-devel git
# Manjaro's image comes with a builder user already.
id builder >/dev/null 2>&1 || useradd -m builder
echo 'builder ALL=(ALL) NOPASSWD: ALL' >/etc/sudoers.d/builder

sum="$(sha256sum "$tarball" | cut -d' ' -f1)"
rm -rf "$root/aur"
mkdir "$root/aur"
cp -r "$root"/packaging/arch/* "$root/aur/"
sed -i -e "s/^pkgver=.*/pkgver=$version/" \
    -e "0,/^sha256sums=('[^']*'/s//sha256sums=('$sum'/" "$root/aur/$app/PKGBUILD"
chown -R builder "$root/aur"
for dir in "$root"/aur/*/; do
    name="$(basename "$dir")"
    [ "$name" = "$app" ] || sed -i "s/^pkgver=.*/pkgver=$version.r0.g0000000/" "$dir/PKGBUILD"
    (cd "$dir" && sudo -u builder makepkg --printsrcinfo | tee .SRCINFO >/dev/null)
    if [ "$name" != "$app" ]; then
        work="$(mktemp -d)"
        cp -r "$dir/." "$work"
        chown -R builder "$work"
        (cd "$work" && sudo -u builder makepkg --nobuild --nodeps --noconfirm)
    fi
done

build="$(mktemp -d)"
cp "$root/aur/$app/PKGBUILD" "$tarball" "$build/"
[ "$release" = release ] || echo 'options=(!lto)' >>"$build/PKGBUILD"
chown -R builder "$build"
prefix="$(tr '[:lower:]-' '[:upper:]_' <<<"$app")"
keep="$(compgen -e | grep "^${prefix}_" | paste -sd, -)" || true
(cd "$build" && sudo -u builder ${keep:+--preserve-env="$keep"} makepkg --syncdeps --noconfirm)

mkdir -p "$root/pkg"
for file in "$build/$app-$version"-*-x86_64.pkg.tar.zst; do
    # The package is still the app; only Manjaro's file is named apart, as Ubuntu's deb is.
    name="$(basename "$file")"
    [ "$flavor" = manjaro ] && name="$app-manjaro-${name#"$app"-}"
    cp "$file" "$root/pkg/$name"
done
