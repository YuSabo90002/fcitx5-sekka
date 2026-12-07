#!/usr/bin/env bash
# Build the fcitx5-sekka distribution package (.deb on Ubuntu 26.04, .rpm on Fedora 44/45).
#
#   bash packaging/build-packages.sh <libsekka-src-dir> <out-dir>
#
# Run from the fcitx5-sekka root, as root, inside a disposable container of the target
# distribution (ubuntu:26.04, fedora:44 or fedora:45). An fcitx5 addon is tied to the
# fcitx5 it was built against (libFcitx5Core.so.7), so the package is built with that
# release's own fcitx5 development packages.
#
# It installs the build dependencies with the distribution's package manager, Rust 1.100.1
# through rustup and a pinned, SHA256-verified cargo-c and nFPM. It builds the libsekka
# found in <libsekka-src-dir> and installs it into /usr of the container (for the build
# only: the package depends on the libsekka package instead of bundling the library). It
# then builds the addon and the master dictionary (-DSEKKA_BUILD_DICT=ON; SKK-JISYO.L is
# fetched at the commit and SHA256 pinned in cmake/FetchSkkJisyo.cmake), installs them into
# a staging root and packages them with packaging/nfpm.yaml, together with
# packaging/LICENSE.dictionary (the source and license of the dictionary data). It writes
# exactly one file into <out-dir>:
#
#   fcitx5-sekka_<version>-1.ubuntu26.04_amd64.deb   on Ubuntu 26.04
#   fcitx5-sekka-<version>-1.fc<NN>.x86_64.rpm       on Fedora <NN> (44 or 45)
#
# The release inside the .deb stays 1~ubuntu26.04 (the tilde keeps dpkg's version order),
# but the file name uses a dot: GitHub replaces a tilde in a release asset name with a dot,
# so a dotted name keeps the asset, SHA256SUMS and the documentation in agreement.
#
# <version> is project(fcitx5-sekka VERSION ...) of CMakeLists.txt; the minimum libsekka
# version the package depends on is printed by bin/sekka_version.sh, and the exclusive upper
# bound (the next version with another SONAME) by bin/sekka_version.sh --upper-bound. Neither
# source tree is written to: cargo and CMake build into a scratch directory.
set -euo pipefail

usage() {
  echo "usage: bash packaging/build-packages.sh <libsekka-src-dir> <out-dir>" >&2
  exit 2
}
[ "$#" -eq 2 ] || usage
libsekka_src=$1
out_dir=$2

# Pinned tools. Bumping one of them means updating its SHA256 too.
rust_version=1.100.1
rustup_version=1.29.3
rustup_sha256=b1c8cb14e30889e7e2999e6b69e62d9e9b9ffc0f4df8180564d306d9680e6c55
cargo_c_version=0.10.28
cargo_c_sha256=debde8114216946e3f48cd8ec0c92e79734ec728baacd73e99d2889b56f18b3b
nfpm_version=2.49.0
nfpm_sha256=2afaa5ffb5e3493402e31e7c67a5a1fb42133e3f66fc315ca0051934125561c7

# This script installs packages and libsekka system-wide, so it refuses to run anywhere but
# as root in a disposable container (or a GitHub Actions job).
if [ "$(id -u)" -ne 0 ] ||
  { [ ! -e /.dockerenv ] && [ ! -e /run/.containerenv ] && [ "${GITHUB_ACTIONS:-}" != "true" ]; }; then
  echo "build-packages.sh: must run as root inside a disposable container" >&2
  exit 1
fi

src_dir=$(pwd)
if [ ! -f "$src_dir/CMakeLists.txt" ] || [ ! -f "$src_dir/packaging/nfpm.yaml" ]; then
  echo "build-packages.sh: run from the fcitx5-sekka root (packaging/nfpm.yaml not found in $src_dir)" >&2
  exit 1
fi
if [ ! -f "$libsekka_src/Cargo.toml" ]; then
  echo "build-packages.sh: $libsekka_src is not a libsekka source tree (no Cargo.toml)" >&2
  exit 1
fi
libsekka_src=$(cd "$libsekka_src" && pwd)

# Supported targets only. Any other distribution or release stops here, before anything is
# installed: an addon built against another release's fcitx5 is not claimed to work.
# shellcheck source=/dev/null
. /etc/os-release
case "${ID:-}:${VERSION_ID:-}" in
  ubuntu:26.04)
    format=deb
    libdir=/usr/lib/x86_64-linux-gnu
    release="1~ubuntu${VERSION_ID}"
    ;;
  fedora:44 | fedora:45)
    format=rpm
    libdir=/usr/lib64
    release="1.fc${VERSION_ID}"
    ;;
  *)
    echo "build-packages.sh: unsupported distribution '${ID:-?} ${VERSION_ID:-?}'" \
      "(supported: ubuntu 26.04, fedora 44, fedora 45)" >&2
    exit 1
    ;;
esac

# The package version and the libsekka version it needs, from the sources.
version=$(sed -n 's/^project(fcitx5-sekka VERSION \([0-9][0-9.]*\).*/\1/p' CMakeLists.txt)
lib_version=$(sh bin/sekka_version.sh)
lib_upper=$(sh bin/sekka_version.sh --upper-bound)
if [ -z "$version" ] || [ -z "$lib_version" ] || [ -z "$lib_upper" ]; then
  echo "build-packages.sh: could not read the versions from CMakeLists.txt" >&2
  exit 1
fi
echo "build-packages.sh: fcitx5-sekka $version-$release ($format," \
  "libsekka >= $lib_version, < $lib_upper) for $ID $VERSION_ID"

# (1) Build dependencies from the distribution, including its fcitx5 (5.1.13 or later).
if [ "$format" = deb ]; then
  export DEBIAN_FRONTEND=noninteractive
  apt-get update
  apt-get install -y --no-install-recommends \
    ca-certificates curl g++ libc6-dev make cmake extra-cmake-modules gettext pkg-config \
    libfcitx5core-dev libfcitx5utils-dev fcitx5-modules-dev
else
  dnf install -y \
    ca-certificates curl gcc gcc-c++ make cmake extra-cmake-modules gettext pkgconf-pkg-config \
    fcitx5-devel
fi

# Download a URL to a file and check its SHA256.
fetch_verified() {
  local url=$1 dest=$2 sha256=$3
  curl -fsSL --retry 3 -o "$dest" "$url"
  echo "$sha256  $dest" | sha256sum -c
}

# (2) Rust through rustup (the distribution's Rust is too old), cargo-c and nFPM.
work=$(mktemp -d /tmp/fcitx5-sekka-pkg.XXXXXX)
tools="$work/tools"
mkdir -p "$tools"
export RUSTUP_HOME="$work/rustup" CARGO_HOME="$work/cargo"
fetch_verified \
  "https://static.rust-lang.org/rustup/archive/$rustup_version/x86_64-unknown-linux-gnu/rustup-init" \
  "$tools/rustup-init" "$rustup_sha256"
chmod +x "$tools/rustup-init"
"$tools/rustup-init" -y --no-modify-path --profile minimal --default-toolchain "$rust_version"
# Pin the toolchain explicitly, whatever rust-toolchain file a parent directory may carry.
export RUSTUP_TOOLCHAIN="$rust_version"
export PATH="$CARGO_HOME/bin:$tools:$PATH"

fetch_verified \
  "https://github.com/lu-zero/cargo-c/releases/download/v$cargo_c_version/cargo-c-x86_64-unknown-linux-musl.tar.gz" \
  "$work/cargo-c.tar.gz" "$cargo_c_sha256"
tar -xzf "$work/cargo-c.tar.gz" -C "$CARGO_HOME/bin"
fetch_verified \
  "https://github.com/goreleaser/nfpm/releases/download/v$nfpm_version/nfpm_${nfpm_version}_Linux_x86_64.tar.gz" \
  "$work/nfpm.tar.gz" "$nfpm_sha256"
tar -xzf "$work/nfpm.tar.gz" -C "$tools" nfpm

rustc --version
cargo cinstall --version

# (3) libsekka into /usr of this container, for the build only, and sekka-dict-tool for
# generating the master dictionary.
export CARGO_TARGET_DIR="$work/libsekka-target"
(
  cd "$libsekka_src"
  cargo cinstall --locked --release --library-type cdylib --prefix=/usr --libdir="$libdir"
  cargo build --locked --release --bin sekka-dict-tool
)
ldconfig
pkg-config --modversion sekka

# (4) SKK-JISYO.L at the commit pinned in cmake/FetchSkkJisyo.cmake, verified by the SHA256
# pinned there (both read from that file, so the pin lives in one place). It is fetched here
# and handed to CMake through SEKKA_SKKJISYO_SOURCE rather than by FetchSkkJisyo.cmake's own
# file(DOWNLOAD): the SHA256 `set()` there has no CACHE keyword, so its docstring becomes
# part of EXPECTED_HASH and the download fails its hash check.
fetch_cmake="$src_dir/cmake/FetchSkkJisyo.cmake"
skkjisyo_commit=$(sed -n 's/^set(SEKKA_SKKJISYO_COMMIT "\([0-9a-f]*\)".*/\1/p' "$fetch_cmake")
skkjisyo_sha256=$(sed -n 's/^set(SEKKA_SKKJISYO_SHA256 "\([0-9a-f]*\)".*/\1/p' "$fetch_cmake")
if [ -z "$skkjisyo_commit" ] || [ -z "$skkjisyo_sha256" ]; then
  echo "build-packages.sh: could not read the SKK-JISYO.L pin from $fetch_cmake" >&2
  exit 1
fi
skkjisyo="$work/SKK-JISYO.L"
fetch_verified "https://raw.githubusercontent.com/skk-dev/dict/$skkjisyo_commit/SKK-JISYO.L" \
  "$skkjisyo" "$skkjisyo_sha256"

# (5) The addon and the master dictionary, staged with DESTDIR. fcitx5's CMake config puts
# the addon into its own addon dir (<libdir>/fcitx5). ENABLE_TEST stays off: the tests are
# run by CI as a regular user, not here as root.
build_dir="$work/build"
stage="$work/stage"
cmake -S "$src_dir" -B "$build_dir" \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX=/usr \
  -DSEKKA_BUILD_DICT=ON \
  -DSEKKA_SKKJISYO_SOURCE="$skkjisyo" \
  -DSEKKA_DICT_TOOL="$CARGO_TARGET_DIR/release/sekka-dict-tool"
cmake --build "$build_dir" --parallel
DESTDIR="$stage" cmake --install "$build_dir"
install -Dm0644 "$src_dir/LICENSE" "$stage/usr/share/doc/fcitx5-sekka/LICENSE"
install -Dm0644 "$src_dir/packaging/LICENSE.dictionary" \
  "$stage/usr/share/doc/fcitx5-sekka/LICENSE.dictionary"
test -f "$stage$libdir/fcitx5/sekka.so"

# (6) Package. nFPM reads the staged files relative to the staging root.
mkdir -p "$out_dir"
out_dir=$(cd "$out_dir" && pwd)
if [ "$format" = deb ]; then
  # nFPM's default name would carry the release's tilde; name the file explicitly instead.
  package="$out_dir/fcitx5-sekka_${version}-${release/\~/.}_amd64.deb"
  target="$package"
else
  package="$out_dir/fcitx5-sekka-${version}-${release}.x86_64.rpm"
  target="$out_dir/"
fi
(
  cd "$stage"
  SEKKA_VERSION="$version" SEKKA_RELEASE="$release" SEKKA_LIB_VERSION="$lib_version" \
    SEKKA_LIB_UPPER="$lib_upper" \
    nfpm package --config "$src_dir/packaging/nfpm.yaml" --packager "$format" --target "$target"
)

if [ ! -f "$package" ]; then
  echo "build-packages.sh: expected package $package was not written" >&2
  exit 1
fi

# (7) nfpm.yaml lists the files one by one, so make sure nothing that `cmake --install`
# staged (a new translation, for example) was left out of the package.
staged=$(cd "$stage" && find . \( -type f -o -type l \) | sed 's|^\.||' | sort)
if [ "$format" = deb ]; then
  packaged=$(dpkg-deb --fsys-tarfile "$package" | tar -t | sed -e 's|^\.||' -e '/\/$/d' | sort)
else
  packaged=$(rpm -qlp "$package" | sort)
fi
if [ "$staged" != "$packaged" ]; then
  echo "build-packages.sh: the package contents differ from the staged files:" >&2
  diff <(echo "$staged") <(echo "$packaged") >&2 || true
  rm -f "$package"
  exit 1
fi

rm -rf "$work"
echo "build-packages.sh: wrote $package"
