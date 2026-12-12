# fcitx5-sekka の辞書

[English version](dictionary.en.md)

## マスター辞書

既定では辞書を生成しない。`-DSEKKA_BUILD_DICT=ON` を明示したときだけ、SKK-JISYO.L
（固定コミット＋SHA256 で検証）を取得して `master-dict.db` を生成し、
`${FCITX_INSTALL_PKGDATADIR}/sekka/` へ 0444 でインストールする。

```sh
cmake -S . -B build -DSEKKA_BUILD_DICT=ON -DSEKKA_DICT_TOOL=/path/to/sekka-dict-tool
cmake --build build
```

オフライン環境では `-DSEKKA_SKKJISYO_SOURCE=<取得済みSKK-JISYO.Lのパス>` を指定する。

生成物は 0444 である必要がある。マスター辞書は mmap されるため、実行ユーザーから
書き込み可能なパスに置かれているとアドオンがロードを拒否する（mmap 中の書き換えによる
SIGBUS を避けるため）。

## 辞書の探索

設定の「辞書パス」が空のとき（既定）、Sekka は `sekka/master-dict.db` を fcitx5 のデータ
ディレクトリから次の順に探し、最初に読み込めた1つを使う。

1. `$XDG_DATA_HOME/fcitx5/`（未設定なら `~/.local/share/fcitx5/`）
2. `$XDG_DATA_DIRS` に並ぶ各ディレクトリの `fcitx5/`（先頭から順に）
3. fcitx5 自身のインストール先のデータディレクトリ（例: `/usr/share/fcitx5/`）

- 自分で用意した辞書を使うときは `$XDG_DATA_HOME/fcitx5/sekka/master-dict.db` に置く。
  システムの辞書より優先される。
- 辞書ファイルは実行ユーザーから書き込めない状態（`sekka-dict-tool` の出力どおり 0444）で
  置く。書き込み可能・壊れている・読めない辞書は、理由を通知したうえで飛ばし、次の候補を
  試す（書き込み可能な辞書を拒否する理由は「マスター辞書」の節の mmap と SIGBUS の説明を
  参照）。
- どこにも見つからないときは、探した場所を並べた通知が出る（多いときは先頭3件と残りの
  件数）。辞書が無くても入力は止まらず、ひらがなのまま確定できる。
- 「辞書パス」にパスを書くと、探索せずにそのパスだけを使う。そのパスが読めなくても、
  探索で見つかる別の辞書へはフォールバックしない（打ち間違いに気づけるようにするため）。
- 0.1.0 の既定値 `/usr/share/fcitx5/sekka/master-dict.db` が設定に残っている場合は、
  空と同じに扱って探索する。設定ファイルは書き換えない。
- NixOS など `/usr/share` を持たない環境でも、fcitx5-sekka を入れた prefix の `share` が
  `XDG_DATA_DIRS` に載っていれば設定は要らない。
