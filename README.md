<p align="center"><img src="data/icons/fcitx-sekka.svg" width="128" alt="Sekka"></p>

# fcitx5-sekka

[fcitx5](https://github.com/fcitx/fcitx5) で [Sekka](https://github.com/kiyoka/sekka)
（石火）の入力方式を使うためのインプットメソッドアドオン。

変換エンジンは [libsekka](https://github.com/YuSabo90002/libsekka) を用いる。

[English version](README.en.md)

## Sekka のリポジトリ

| リポジトリ | 使うところ |
|---|---|
| [fcitx5-sekka](https://github.com/YuSabo90002/fcitx5-sekka) | Linux の fcitx5 |
| [ibus-sekka](https://github.com/YuSabo90002/ibus-sekka) | Linux の IBus（Ubuntu・Fedora の GNOME など） |
| [windows-sekka](https://github.com/YuSabo90002/windows-sekka) | Windows |
| [libsekka](https://github.com/YuSabo90002/libsekka) | 上の3つが使う変換ライブラリ |

## 操作の例

モード切替のキーは無い。ローマ字入力の**大文字の位置**が変換の種類を決める。

| 打鍵 | 結果 |
|---|---|
| `kanji` + Ctrl-J | かんじ（ひらがなのまま） |
| `Kanji` + Ctrl-J | 漢字 |
| `kanJi` + Ctrl-J | 感じ（送り仮名付き） |

## 文書

- [操作](docs/usage.md): 基本の打ち方、fcitx5 での見え方
- [インストール](docs/install.md): Nix・NixOS、Cachix のバイナリキャッシュ、Debian 系・Red Hat 系（GitHub Release）、パッケージの無い版
- [ビルド](docs/build.md): 依存、ビルド
- [辞書](docs/dictionary.md): マスター辞書、辞書の探索
- [設定](docs/settings.md): 設定の項目と既定値
- [変更点](CHANGELOG.md): 版ごとの変更点

どの版の Sekka でも同じ操作は、libsekka の [Sekka の使い方](https://github.com/YuSabo90002/libsekka/blob/master/docs/usage.md) にまとめてある。

## ライセンス

GPL-3.0-or-later。詳細は [LICENSE](LICENSE)。

パッケージ（Nix の flake・GitHub Release の .deb・.rpm）が含むマスター辞書 `master-dict.db` は、
辞書データ SKK-JISYO.L（<https://github.com/skk-dev/dict>、コミットは `cmake/FetchSkkJisyo.cmake`
で固定）から生成した派生物で、SKK-JISYO.L と同じ GPL-2.0 以降で配る。辞書の出典とライセンスは、
Nix のパッケージでは `share/doc/fcitx5-sekka/DICTIONARY`、.deb・.rpm では
`/usr/share/doc/fcitx5-sekka/LICENSE.dictionary` に入る。
