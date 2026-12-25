<div align="center">

<img src="data/icons/fcitx-sekka.svg" width="112" alt="Sekka">

# fcitx5-sekka

### 日本語入力に、モードはいらない。

[English version](README.en.md)

<img src="docs/demo.svg" width="760" alt="Neko、ga、PC/no、Ue、de、neTeru. を、それぞれ Ctrl-J で変換して「猫がPCの上で寝てる。」と打つ様子">

</div>

Kiyoka Nishiyama 作の [Sekka](https://github.com/kiyoka/sekka)（石火）の打ち方を、Linux の
[fcitx5](https://github.com/fcitx/fcitx5) で使うための入力メソッドです。IBus をお使いなら
[ibus-sekka](https://github.com/YuSabo90002/ibus-sekka) を選んでください。打ち方と変換の結果は同じです。

## こう打ちます

日本語も英語も、切り替えずにそのまま打ちます。日本語にしたいところで Ctrl-J を押すだけです。

- **モードが無い。** 「いま、日本語入力だっけ？」と確かめることがなくなります。`PC` のような英字は、打った
  とおりに入ります。
- **大文字で漢字になる。** 漢字にしたい語は最初の文字を、送り仮名のある語は送り仮名の始まりを大文字にします。

  | 打鍵 | 結果 |
  |---|---|
  | `kanji` Ctrl-J | かんじ |
  | `Kanji` Ctrl-J | 漢字 |
  | `kanJi` Ctrl-J | 感じ |

- **区切りは自分で決める。** 語ごとに変換するので、変換の後で文節を直すことがありません。
- **打ち間違えても見つかる。** `Nihogno` と打っても「日本語」が出ます。

続きは [Sekka の使い方](https://github.com/YuSabo90002/libsekka/blob/master/docs/usage.md) にあります。

## 入れ方

ビルド済みのものは Linux の x86_64 だけで、辞書も入っています。

- **Ubuntu 26.04・Fedora 44・Fedora 45:** リリースのページの .deb・.rpm で入れます。
  [libsekka](https://github.com/YuSabo90002/libsekka/releases) と [fcitx5-sekka](https://github.com/YuSabo90002/fcitx5-sekka/releases) の2つが要ります。
- **Nix・NixOS:** このリポジトリの flake で入れます。

入れたら fcitx5 を起動し直し、fcitx5 の設定で Sekka を足してください。手順は
[docs/install.md](docs/install.md) にあります。

## 文書

- [インストール](docs/install.md): Ubuntu・Fedora、Nix・NixOS、Cachix のバイナリキャッシュ、パッケージの無い版
- [操作](docs/usage.md): 基本の打ち方、fcitx5 での見え方
- [設定](docs/settings.md): 設定の項目と既定値
- [辞書](docs/dictionary.md): マスター辞書、辞書の探索
- [ビルド](docs/build.md): 依存、ビルド
- [変更点](CHANGELOG.md): 版ごとの変更点

どの版の Sekka でも同じ操作は、libsekka の [Sekka の使い方](https://github.com/YuSabo90002/libsekka/blob/master/docs/usage.md) にまとめてあります。

## Sekka のリポジトリ

| リポジトリ | 使うところ |
|---|---|
| [fcitx5-sekka](https://github.com/YuSabo90002/fcitx5-sekka) | Linux の fcitx5 |
| [ibus-sekka](https://github.com/YuSabo90002/ibus-sekka) | Linux の IBus（Ubuntu・Fedora の GNOME など） |
| [windows-sekka](https://github.com/YuSabo90002/windows-sekka) | Windows |
| [libsekka](https://github.com/YuSabo90002/libsekka) | 上の3つが使う変換ライブラリ |

## ライセンス

GPL-3.0-or-later です。詳細は [LICENSE](LICENSE) にあります。

パッケージ（.deb・.rpm と Nix の flake）が含むマスター辞書 `master-dict.db` は、辞書データ SKK-JISYO.L
（<https://github.com/skk-dev/dict>、コミットは `cmake/FetchSkkJisyo.cmake` で固定）から生成した派生物で、SKK-JISYO.L と
同じ GPL-2.0 以降で配ります。辞書の出典とライセンスは、.deb・.rpm では
`/usr/share/doc/fcitx5-sekka/LICENSE.dictionary` に、Nix のパッケージでは
`share/doc/fcitx5-sekka/DICTIONARY` に入ります。
