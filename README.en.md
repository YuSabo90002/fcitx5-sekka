<div align="center">

<img src="data/icons/fcitx-sekka.svg" width="112" alt="Sekka">

# fcitx5-sekka

### Japanese input without modes.

[日本語版 / Japanese version](README.md)

<img src="docs/demo.svg" width="760" alt="Typing 猫がPCの上で寝てる。 (the cat is sleeping on the PC) as Neko, ga, PC/no, Ue, de and neTeru., each converted with Ctrl-J">

</div>

An input method that brings the typing style of [Sekka](https://github.com/kiyoka/sekka) by
Kiyoka Nishiyama to [fcitx5](https://github.com/fcitx/fcitx5) on Linux. If you use IBus, choose
[ibus-sekka](https://github.com/YuSabo90002/ibus-sekka). Typing and conversion results are the same.

## How to type

Type Japanese and English without switching anything, and press Ctrl-J where you want Japanese.

- **No modes.** You never have to check whether Japanese input is on. English such as `PC` goes in as
  you type it.
- **Uppercase makes kanji.** Start a word with an uppercase letter to get kanji. For a word with
  okurigana, make the letter where the okurigana starts uppercase.

  | Keystrokes | Result |
  |---|---|
  | `kanji` Ctrl-J | かんじ |
  | `Kanji` Ctrl-J | 漢字 |
  | `kanJi` Ctrl-J | 感じ |

- **You decide where words end.** Each word is converted on its own, so there are no clause boundaries
  to fix after converting.
- **Typos still find the word.** Typing `Nihogno` gives 日本語.

There is more in [Using Sekka](https://github.com/YuSabo90002/libsekka/blob/master/docs/usage.en.md).

## Installation

The prebuilt packages are for Linux on x86_64 only and include the dictionary.

- **Ubuntu 26.04, Fedora 44 and Fedora 45:** install the .deb or .rpm from the releases pages. You need
  both [libsekka](https://github.com/YuSabo90002/libsekka/releases) and [fcitx5-sekka](https://github.com/YuSabo90002/fcitx5-sekka/releases).
- **Nix and NixOS:** use the flake of this repository.

After installing, restart fcitx5 and add Sekka in the fcitx5 configuration. The steps are in
[docs/install.en.md](docs/install.en.md).

## Documentation

- [Installation](docs/install.en.md): Ubuntu and Fedora, Nix and NixOS, the Cachix binary cache, releases without a package
- [Usage](docs/usage.en.md): basic typing, how it looks in fcitx5
- [Configuration](docs/settings.en.md): the settings and their defaults
- [Dictionaries](docs/dictionary.en.md): the master dictionary, dictionary search
- [Building](docs/build.en.md): dependencies, building
- [Changes](CHANGELOG.md): the changes of each version (in Japanese)

What works the same way in every version of Sekka is described in
[Using Sekka](https://github.com/YuSabo90002/libsekka/blob/master/docs/usage.en.md) of libsekka.

## Sekka repositories

| Repository | For |
|---|---|
| [fcitx5-sekka](https://github.com/YuSabo90002/fcitx5-sekka) | fcitx5 on Linux |
| [ibus-sekka](https://github.com/YuSabo90002/ibus-sekka) | IBus on Linux (GNOME on Ubuntu and Fedora, and others) |
| [windows-sekka](https://github.com/YuSabo90002/windows-sekka) | Windows |
| [libsekka](https://github.com/YuSabo90002/libsekka) | the conversion library the three above use |

## License

GPL-3.0-or-later; see [LICENSE](LICENSE).

The master dictionary `master-dict.db` included in the packages (the .deb and .rpm files and the Nix
flake) is generated from the dictionary data SKK-JISYO.L (<https://github.com/skk-dev/dict>, at the commit
pinned in `cmake/FetchSkkJisyo.cmake`). It is a derived work of SKK-JISYO.L and is distributed under
the same license, GPL-2.0-or-later. The source and license of the dictionary are installed as
`/usr/share/doc/fcitx5-sekka/LICENSE.dictionary` by the .deb and .rpm packages and as
`share/doc/fcitx5-sekka/DICTIONARY` in the Nix package.
