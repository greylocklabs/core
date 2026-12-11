#!/usr/bin/env bash
# Checks what core/tooling/arch-missing.sh says after a made-up app's release, with a stand-in gh
# that records the issue it is asked to open.
#
#   tests/arch_test.sh
set -euo pipefail

repo="$(cd "$(dirname "$0")/.." && pwd)"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
failures=0
fail() {
    echo "FAIL: $*"
    failures=$((failures + 1))
}

mkdir -p "$tmp/bin" "$tmp/app/dist"
cat >"$tmp/bin/gh" <<'GH'
#!/usr/bin/env bash
case "$1" in
    label) [ -z "${LABELLED:-}" ] || echo area:packaging ;;
    issue) printf '%s\n' "$@" >"$ISSUE" ;;
esac
GH
chmod +x "$tmp/bin/gh"
export PATH="$tmp/bin:$PATH" GITHUB_REPOSITORY=demo/demo ISSUE="$tmp/issue"
cd "$tmp/app"
printf 'project(demo\n    VERSION 1.0.0\n)\n' >CMakeLists.txt
missing() { rm -f "$ISSUE"; "$repo/tooling/arch-missing.sh" dist v1.0.0 https://example.org/run; }

touch dist/demo-1.0.0-1-x86_64.pkg.tar.zst dist/demo-manjaro-1.0.0-1-x86_64.pkg.tar.zst
missing
[ ! -e "$ISSUE" ] || fail "an issue opened with both packages there"

rm dist/demo-manjaro-1.0.0-1-x86_64.pkg.tar.zst
LABELLED=1 missing
grep -qx "Add the Manjaro package to v1.0.0" "$ISSUE" || fail "no issue for Manjaro's package"
grep -qx "area:packaging" "$ISSUE" || fail "the issue is not labelled"
grep -q "https://example.org/run" "$ISSUE" || fail "the issue does not link the run"

rm dist/demo-1.0.0-1-x86_64.pkg.tar.zst
missing
grep -qx "Add the Arch and Manjaro packages to v1.0.0" "$ISSUE" || fail "no issue for both"
! grep -qx -- "--label" "$ISSUE" || fail "labelled where the repository has no label"

if [ "$failures" -gt 0 ]; then
    echo "$failures check(s) failed"
    exit 1
fi
echo "all arch checks passed"
