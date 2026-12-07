#!/bin/sh
# Run from the repository root and print the libsekka version CI should build against.
# Helper for release automation and CI (the same practice as fcitx5-cskk).
#
# With --upper-bound, print instead the first libsekka version this addon cannot use: the
# next version whose SONAME differs (cargo-c: libsekka.so.0.<minor> while the major version
# is 0, libsekka.so.<major> from 1 on). That is the next minor version while the major is 0
# (0.13.0 -> 0.14, 0.9.3 -> 0.10) and the next major version from 1 on (1.2.0 -> 2).
# packaging/build-packages.sh uses it as the exclusive upper bound of the package dependency.
set -e
if [ "$#" -eq 0 ]; then
    sed -n -e "s/# GITHUB_ACTION_BUILD_SEKKA_VERSION=\(.*\)/\1/p" CMakeLists.txt
    exit 0
fi
if [ "$#" -ne 1 ] || [ "$1" != "--upper-bound" ]; then
    echo "usage: sh bin/sekka_version.sh [--upper-bound]" >&2
    exit 2
fi
version=$(sed -n -e "s/# GITHUB_ACTION_BUILD_SEKKA_VERSION=\(.*\)/\1/p" CMakeLists.txt)
case "$version" in
    *[!0-9.]* | "" | .* | *. | *..* | *.*.*.*)
        echo "sekka_version.sh: GITHUB_ACTION_BUILD_SEKKA_VERSION '$version' is not X.Y.Z" >&2
        exit 1
        ;;
esac
major=${version%%.*}
rest=${version#*.}
minor=${rest%%.*}
if [ "$rest" = "$version" ] || [ "$minor" = "$rest" ]; then
    echo "sekka_version.sh: GITHUB_ACTION_BUILD_SEKKA_VERSION '$version' is not X.Y.Z" >&2
    exit 1
fi
if [ "$major" -eq 0 ]; then
    echo "0.$((minor + 1))"
else
    echo "$((major + 1))"
fi
