fcitx5-sekka is the fcitx5 addon for Sekka, a modeless romaji kana-kanji input method. The packages contain the addon and the master dictionary generated from SKK-JISYO.L.

## Packages

The attached packages are built for x86_64 only, each inside the official container of its release, against that release's own fcitx5 (5.1.13 or later is required).

| Distribution | Package |
|---|---|
| Ubuntu 26.04 LTS | `fcitx5-sekka_<fcitx5-sekka-version>-1.ubuntu26.04_amd64.deb` |
| Fedora 44 | `fcitx5-sekka-<fcitx5-sekka-version>-1.fc44.x86_64.rpm` |
| Fedora 45 | `fcitx5-sekka-<fcitx5-sekka-version>-1.fc45.x86_64.rpm` |

Each package depends on the libsekka package of the version this fcitx5-sekka requires, or a later version within the same minor version (for example, fcitx5-sekka 0.13.0 requires libsekka 0.13.0 or later and earlier than 0.14). The version numbers of libsekka and fcitx5-sekka are separate and do not always match. Check the required range in the package dependencies:

```sh
dpkg-deb -f ./fcitx5-sekka_<fcitx5-sekka-version>-1.ubuntu26.04_amd64.deb Depends   # Ubuntu 26.04 LTS
rpm -qpR ./fcitx5-sekka-<fcitx5-sekka-version>-1.fc44.x86_64.rpm | grep libsekka    # Fedora 44
```

Download a libsekka package of a version in that range (usually the newest one in the range) from the libsekka Releases (https://github.com/YuSabo90002/libsekka/releases) and install both together; apt and dnf refuse a libsekka outside the range. For example:

```sh
sudo apt install ./libsekka_<libsekka-version>-1.ubuntu26.04_amd64.deb ./fcitx5-sekka_<fcitx5-sekka-version>-1.ubuntu26.04_amd64.deb   # Ubuntu 26.04 LTS
sudo dnf install ./libsekka-<libsekka-version>-1.fc44.x86_64.rpm ./fcitx5-sekka-<fcitx5-sekka-version>-1.fc44.x86_64.rpm                # Fedora 44
```

Then restart fcitx5 and add Sekka in the fcitx5 configuration.

The packages are not signed and are not served from a package repository, so updates are not delivered automatically. Check the downloads against the attached `SHA256SUMS` before installing:

```sh
sha256sum -c --ignore-missing SHA256SUMS
```

## Releases without a package

No package is provided for these releases:

- Debian 13 (trixie) and Debian 12 (bookworm): their fcitx5 is older than 5.1.13.
- Ubuntu 24.04 LTS and Ubuntu 22.04 LTS: their fcitx5 is older than 5.1.13.
- RHEL 8, 9 and 10 (including EPEL): no fcitx5 packages are available.
- Any architecture other than x86_64.

On other distributions whose fcitx5 is 5.1.13 or later (for example Arch Linux, openSUSE Tumbleweed or Debian testing), build from source as described in docs/build.md (https://github.com/YuSabo90002/fcitx5-sekka/blob/master/docs/build.en.md). On Nix and NixOS, use the flake in this repository as described in docs/install.md (https://github.com/YuSabo90002/fcitx5-sekka/blob/master/docs/install.en.md).

## License

The fcitx5 addon is licensed under GPL-3.0-or-later.

The master dictionary (`/usr/share/fcitx5/sekka/master-dict.db`) is generated from SKK-JISYO.L of the SKK dictionaries (https://github.com/skk-dev/dict), at the commit pinned in `cmake/FetchSkkJisyo.cmake`. It is a derived work of SKK-JISYO.L and is distributed under the same license, GPL-2.0-or-later. The packages install the source and license of the dictionary as `/usr/share/doc/fcitx5-sekka/LICENSE.dictionary`.
