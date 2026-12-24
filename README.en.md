<p align="center"><img src="data/icons/fcitx-sekka.svg" width="128" alt="Sekka"></p>

# fcitx5-sekka

An input method addon for using the [Sekka](https://github.com/kiyoka/sekka) input style in
[fcitx5](https://github.com/fcitx/fcitx5).

The conversion engine is [libsekka](https://github.com/YuSabo90002/libsekka).

[日本語版 / Japanese version](README.md)

## Sekka repositories

| Repository | For |
|---|---|
| [fcitx5-sekka](https://github.com/YuSabo90002/fcitx5-sekka) | fcitx5 on Linux |
| [ibus-sekka](https://github.com/YuSabo90002/ibus-sekka) | IBus on Linux (GNOME on Ubuntu and Fedora, and others) |
| [windows-sekka](https://github.com/YuSabo90002/windows-sekka) | Windows |
| [libsekka](https://github.com/YuSabo90002/libsekka) | the conversion library the three above use |

## Example

There is no mode-switching key. The **position of the uppercase letters** in the romaji
input decides what kind of conversion happens.

| Keystrokes | Result |
|---|---|
| `kanji` + Ctrl-J | かんじ (stays hiragana) |
| `Kanji` + Ctrl-J | 漢字 |
| `kanJi` + Ctrl-J | 感じ (with okurigana) |

## Documentation

- [Usage](docs/usage.en.md): basic typing, how it looks in fcitx5
- [Installation](docs/install.en.md): Nix and NixOS, the Cachix binary cache, Debian and Red Hat families (GitHub Releases), releases without a package
- [Building](docs/build.en.md): dependencies, building
- [Dictionaries](docs/dictionary.en.md): the master dictionary, dictionary search
- [Configuration](docs/settings.en.md): the settings and their defaults
- [Changes](CHANGELOG.md): the changes of each version (in Japanese)

What works the same way in every version of Sekka is described in
[Using Sekka](https://github.com/YuSabo90002/libsekka/blob/master/docs/usage.en.md) of libsekka.

## License

GPL-3.0-or-later; see [LICENSE](LICENSE).

The master dictionary `master-dict.db` included in the packages (the Nix flake and the .deb and
.rpm packages on GitHub Releases) is generated from the dictionary data SKK-JISYO.L
(<https://github.com/skk-dev/dict>, at the commit pinned in `cmake/FetchSkkJisyo.cmake`). It is
a derived work of SKK-JISYO.L and is distributed under the same license, GPL-2.0-or-later. The
source and license of the dictionary are installed as `share/doc/fcitx5-sekka/DICTIONARY` in
the Nix package and as `/usr/share/doc/fcitx5-sekka/LICENSE.dictionary` by the .deb and .rpm
packages.
