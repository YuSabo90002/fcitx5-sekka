# Installing fcitx5-sekka

[日本語版 / Japanese version](install.md)

## Installation

Prebuilt binaries are provided for Linux on x86_64 only, through Nix (the flake) or as .deb and
.rpm packages on GitHub Releases. Both include the master dictionary (`master-dict.db`), so no
separate dictionary is needed. See "License" in the [README](../README.en.md#license) for the source and license of the dictionary.

### Nix and NixOS

`packages.x86_64-linux.default` of the flake in this repository provides the addon and the
dictionary (`lib/fcitx5/sekka.so`, the `sekka.conf` files under `share/fcitx5/`, and
`share/fcitx5/sekka/master-dict.db`). `packages.x86_64-linux.fcitx5-with-sekka` is fcitx5 with
Sekka built in (the same wrapper as NixOS's `i18n.inputMethod.fcitx5.addons`). There are no
outputs for systems other than x86_64-linux.

```sh
nix profile install github:YuSabo90002/fcitx5-sekka
```

On newer Nix, `nix profile add` can be used instead of `nix profile install`. To install fcitx5
from Nix together with Sekka instead of using your distribution's fcitx5, install
`github:YuSabo90002/fcitx5-sekka#fcitx5-with-sekka`. To only build it without installing (the
result appears in `./result`):

```sh
nix build github:YuSabo90002/fcitx5-sekka
```

On NixOS, add the flake to the inputs of your system flake and put the package in
`i18n.inputMethod.fcitx5.addons`:

```nix
{
  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-26.11";
  inputs.sekka.url = "github:YuSabo90002/fcitx5-sekka";

  outputs = { nixpkgs, sekka, ... }: {
    nixosConfigurations.<host> = nixpkgs.lib.nixosSystem {
      system = "x86_64-linux";
      modules = [
        ./configuration.nix
        {
          i18n.inputMethod.enable = true;
          i18n.inputMethod.type = "fcitx5";
          i18n.inputMethod.fcitx5.addons = [ sekka.packages.x86_64-linux.default ];
        }
      ];
    };
  };
}
```

After `nixos-rebuild switch`, log in again and add Sekka in the fcitx5 configuration. The
dictionary is found through `XDG_DATA_DIRS`, so the dictionary path setting is not needed (see
"Dictionary search" in [dictionary.en.md](dictionary.en.md#dictionary-search)).

### The Cachix binary cache

The CI of the public repositories pushes the build results of `master` and of `v*` tags to the
public Cachix cache `sekka` (<https://sekka.cachix.org>). With the cache, the Rust library
(libsekka) and the dictionary do not have to be built locally. With the Cachix CLI, run the
following (it adds the URL and the public key of the cache to your Nix configuration):

```sh
cachix use sekka
```

On NixOS, write it in the configuration instead. Copy the public key exactly as shown on the
<https://sekka.cachix.org> page.

```nix
nix.settings.substituters = [ "https://sekka.cachix.org" ];
nix.settings.trusted-public-keys = [ "<the public key shown on https://sekka.cachix.org>" ];
```

- Using the cache means installing build results signed with that public key as they are,
  without building them again locally. Add it only if you trust that key.
- Adding yourself to Nix's `trusted-users` or enabling `accept-flake-config` is not
  recommended. Adding a user to `trusted-users` effectively gives that user root, and
  `accept-flake-config` accepts flakes changing your Nix configuration without asking. This
  flake has no `nixConfig`, so neither is needed.
- The cache only works when the package is built with the nixpkgs pinned by this flake's
  `flake.lock`. If you replace Sekka's nixpkgs with your own, for example with
  `inputs.sekka.inputs.nixpkgs.follows`, the result differs from the CI build, the cache is
  not used, and the Rust library (libsekka) and the dictionary are built locally.

### Debian and Red Hat families (GitHub Releases)

When a `v*` tag is pushed to a public repository, its CI creates the GitHub Release of that
version and attaches the packages. Packages are provided only for the following releases,
whose fcitx5 is 5.1.13 or later.

| Distribution | libsekka ([Releases](https://github.com/YuSabo90002/libsekka/releases)) | fcitx5-sekka ([Releases](https://github.com/YuSabo90002/fcitx5-sekka/releases)) |
|---|---|---|
| Ubuntu 26.04 LTS | `libsekka_<libsekka-version>-1.ubuntu26.04_amd64.deb` | `fcitx5-sekka_<fcitx5-sekka-version>-1.ubuntu26.04_amd64.deb` |
| Fedora 44 | `libsekka-<libsekka-version>-1.fc44.x86_64.rpm` | `fcitx5-sekka-<fcitx5-sekka-version>-1.fc44.x86_64.rpm` |
| Fedora 45 | `libsekka-<libsekka-version>-1.fc45.x86_64.rpm` | `fcitx5-sekka-<fcitx5-sekka-version>-1.fc45.x86_64.rpm` |

The version numbers of libsekka and fcitx5-sekka are separate and do not always match. The
fcitx5-sekka package depends on the libsekka package of the version it requires, or a later
version within the same minor version (for example, fcitx5-sekka `0.13.0` requires libsekka
`0.13.0` or later and earlier than `0.14`). Download the package for your release from the
fcitx5-sekka Releases, check the libsekka version it requires in its dependencies, and then
download a libsekka package of a version in that range (usually the newest one in the range)
from the libsekka Releases.

```sh
dpkg-deb -f ./fcitx5-sekka_<fcitx5-sekka-version>-1.ubuntu26.04_amd64.deb Depends
rpm -qpR ./fcitx5-sekka-<fcitx5-sekka-version>-1.fc44.x86_64.rpm | grep libsekka
```

apt and dnf refuse to install a libsekka outside that range together with it. Each Release also has `SHA256SUMS`, the SHA256 of
every attached package in the `sha256sum` format. The packages are not signed and are not
served from a package repository, so check them before installing, in the directory you
downloaded them to (the `SHA256SUMS` of the two Releases have the same name, so download them to
separate directories, or check one before downloading the other):

```sh
sha256sum -c --ignore-missing SHA256SUMS
```

Then install the two together (on Fedora 45, read `fc44` as `fc45`):

```sh
sudo apt install ./libsekka_<libsekka-version>-1.ubuntu26.04_amd64.deb ./fcitx5-sekka_<fcitx5-sekka-version>-1.ubuntu26.04_amd64.deb
```

```sh
sudo dnf install ./libsekka-<libsekka-version>-1.fc44.x86_64.rpm ./fcitx5-sekka-<fcitx5-sekka-version>-1.fc44.x86_64.rpm
```

After installing, restart fcitx5 and add Sekka in the fcitx5 configuration. The dictionary is
installed at `/usr/share/fcitx5/sekka/master-dict.db`, and its source and license at
`/usr/share/doc/fcitx5-sekka/LICENSE.dictionary`. The packages are not served from a
repository, so new versions are not delivered automatically. To update, download the packages
from the new Release and install them the same way (check the libsekka version the new
fcitx5-sekka requires as well). When libsekka releases a newer version within the same minor
version (a patch version), you may replace libsekka alone.

### Releases without a package

No package is provided for these releases:

- Debian 13 (trixie) and Debian 12 (bookworm): their fcitx5 is older than 5.1.13.
- Ubuntu 24.04 LTS and Ubuntu 22.04 LTS: their fcitx5 is older than 5.1.13.
- RHEL 8, 9 and 10 (including EPEL): no fcitx5 packages are available.
- Any architecture other than x86_64.

On other distributions whose fcitx5 is 5.1.13 or later (for example Arch Linux, openSUSE
Tumbleweed or Debian testing), build from source as described in "Building" in [build.en.md](build.en.md#building).
