#!/bin/sh
# Release Sky Strike: check, build, publish to the games site, and check what went up.
#   tools/release.sh <version> ["notes for the download page"]
# Commit your changes first (the release is built from what is committed). Steps:
#   1. the tree must be clean; main is pushed to origin if it is ahead
#   2. tests: every tune, and a few minutes of the attract-mode autopilot in the off-screen harness
#   3. builds: make dist (Mac + Windows zips), the web build
#   4. publish (the site's publish.mjs in $DOWNLOADS): add the zips, put up the web build, push
#   5. download every file back from the live site and compare it with what was built
# Options (environment): DRY=1  stop after the builds (nothing published);  DOWNLOADS, SITE_URL.
set -e
cd "$(dirname "$0")/.."
ROOT=$PWD
DL=${DOWNLOADS:-$HOME/Documents/downloads}
SITE=${SITE_URL:-https://games.julicher.net}
ID=sky-strike
VER=$1
NOTES=${2:-}
die() { echo "release: $*" >&2; exit 1; }
step() { printf '\n== %s\n' "$*"; }

[ -n "$VER" ] || die "usage: tools/release.sh <version> [\"notes\"]"
echo "$VER" | grep -Eq '^[0-9A-Za-z._-]+$' || die "bad version \"$VER\""
[ -n "$DRY" ] || [ -f "$DL/publish.mjs" ] || die "no publish.mjs in $DL"   # (publish.mjs refuses a version already out)

step "1. git"
[ -z "$(git status --porcelain --untracked-files=no)" ] || die "uncommitted changes: commit them first (git status)"
BRANCH=$(git rev-parse --abbrev-ref HEAD)
[ "$BRANCH" = main ] || die "on branch $BRANCH, not main"
git fetch -q origin main
[ "$(git rev-list --count HEAD..origin/main)" = 0 ] || die "origin/main has commits this checkout lacks: pull first"
if [ "$(git rev-list --count origin/main..HEAD)" != 0 ]; then git push -q origin main; echo "pushed"; else echo "up to date"; fi
echo "releasing $(git log --oneline -1) as $VER"

step "2. tests"
make -s build/skystrike build/sim >/dev/null
./build/skystrike --check | tail -1 | grep -q '^0 bad' || die "a tune is broken (./build/skystrike --check)"
T=$(mktemp -d)
for m in 1 2 3 4 5; do ./build/sim "$T" "$m" 3000 3000 >/dev/null || die "the harness failed on mission $m"; done
echo "tunes ok, harness ok"

step "3. builds"
make -s dist >/dev/null || die "make dist failed"
make -s web >/dev/null || die "web build failed"
for f in build/Sky-Strike-mac.zip build/Sky-Strike-windows.zip build/web/index.html build/web/skystrike.js build/web/skystrike.wasm; do
    [ -s "$f" ] || die "missing $f"
done
ls -l build/Sky-Strike-mac.zip build/Sky-Strike-windows.zip build/web/skystrike.wasm | awk '{print $5, $9}'
[ -z "$DRY" ] || { echo "DRY: built, nothing published"; exit 0; }

step "4. publish"
cd "$DL"
node publish.mjs add $ID "$VER" --notes "$NOTES" mac="$ROOT/build/Sky-Strike-mac.zip" win="$ROOT/build/Sky-Strike-windows.zip"
node publish.mjs play $ID "$ROOT/build/web"
node publish.mjs push
cd "$ROOT"

step "5. check the live site"
bad=0
chk() {
    live=$(curl -fsS --retry 2 "$SITE/$1" | shasum -a 256 | cut -c1-16)
    mine=$(shasum -a 256 "$2" | cut -c1-16)
    if [ "$live" = "$mine" ]; then echo "ok  $1 ($mine)"; else echo "BAD $1: live $live, built $mine"; bad=1; fi
}
chk "files/$ID/$VER/Sky-Strike-mac.zip" build/Sky-Strike-mac.zip
chk "files/$ID/$VER/Sky-Strike-windows.zip" build/Sky-Strike-windows.zip
chk play/$ID/skystrike.wasm build/web/skystrike.wasm
chk play/$ID/skystrike.js build/web/skystrike.js
[ $bad = 0 ] || die "the live site doesn't match the build"
printf '\nSky Strike %s is live at %s\n' "$VER" "$SITE"
