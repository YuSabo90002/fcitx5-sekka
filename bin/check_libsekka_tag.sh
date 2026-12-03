#!/bin/sh
# Run from the fcitx5-sekka root (like bin/sekka_version.sh) with no arguments.
# Checks that the libsekka tag pinned by flake.nix, and by flake.lock when it
# exists, equals "v" + the version printed by bin/sekka_version.sh
# (GITHUB_ACTION_BUILD_SEKKA_VERSION in CMakeLists.txt).
# Exits 0 when they match; otherwise prints the reason to stderr and exits 1.
set -u

fail() {
    echo "check_libsekka_tag: $*" >&2
    exit 1
}

[ -f CMakeLists.txt ] || fail "CMakeLists.txt not found; run from the fcitx5-sekka root"
[ -f flake.nix ] || fail "flake.nix not found; run from the fcitx5-sekka root"

version=$(sh bin/sekka_version.sh) || fail "bin/sekka_version.sh failed"
[ -n "$version" ] || fail "GITHUB_ACTION_BUILD_SEKKA_VERSION is missing from CMakeLists.txt"
expected="v$version"

# The input line looks like: libsekka.url = "github:YuSabo90002/libsekka/v0.11.0";
flake_tag=$(sed -n -e 's|^[[:space:]]*libsekka\.url[[:space:]]*=[[:space:]]*"github:YuSabo90002/libsekka/\([^"]*\)".*|\1|p' flake.nix)
[ -n "$flake_tag" ] || fail "no libsekka.url = \"github:YuSabo90002/libsekka/<tag>\" line in flake.nix"
[ "$(printf '%s\n' "$flake_tag" | wc -l)" -eq 1 ] || fail "more than one libsekka.url line in flake.nix"
[ "$flake_tag" = "$expected" ] ||
    fail "flake.nix pins libsekka $flake_tag but CMakeLists.txt expects $expected"

if [ -f flake.lock ]; then
    command -v python3 >/dev/null 2>&1 || fail "python3 is needed to read flake.lock"
    lock_ref=$(python3 -c '
import json, sys
lock = json.load(open("flake.lock", encoding="utf-8"))
name = lock["nodes"][lock["root"]]["inputs"]["libsekka"]
print(lock["nodes"][name]["original"]["ref"])
' 2>/dev/null) || fail "cannot read nodes.libsekka.original.ref from flake.lock"
    [ "$lock_ref" = "$expected" ] ||
        fail "flake.lock pins libsekka $lock_ref but CMakeLists.txt expects $expected"
fi

exit 0
