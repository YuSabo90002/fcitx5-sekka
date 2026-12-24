# fcitx5-sekka の操作

[English version](usage.en.md)

## まず使ってみる

fcitx5 の入力メソッドを Sekka に切り替えて、次のとおり打ってみてください。

| 打つキー | 出る文字 |
|---|---|
| `Nihongo` Ctrl-J | 日本語 |
| `desu` Ctrl-J | です |
| `kanJi` Ctrl-J | 感じ |

- 漢字にしたい語は**最初の文字を大文字**にし、ひらがなでよいところは小文字で打ちます。送り仮名のある語は、
  **送り仮名の始まりを大文字**にします。
- 変換した文字は、そのまま次を打てば確定します。
- 違う語が出たら、もう一度 Ctrl-J を押します。候補ウィンドウが開くので、選びたい候補のラベルのキー
  （`a` `s` `d` `f` `j` `k` `l`）を押します。
- 英語は、Ctrl-J を押さずに打ってスペースや Enter を押せば、打ったとおりに入ります。

## fcitx5 での見え方

- **押す前の目安**: ローマ字を打っている間、いま Ctrl-J を押すと出る語が、入力パネルの上の行に `[日本語]` の
  ように出ます。
- **単語登録**（Ctrl-R）: 登録する読みがアプリの入力位置に、打っている語が入力パネルの上の行に出ます。
- **辞書から消す**（Ctrl-X）: 「辞書から消す？」の問いも、入力パネルの上の行に出ます。

キーの割り当てや候補の並べ方は、fcitx5 の設定ツールで変えられます。項目は[設定](settings.md)を見てください。

## もっと詳しく

ここから先の操作は、どの版の Sekka でも同じなので、[Sekka の使い方](https://github.com/YuSabo90002/libsekka/blob/master/docs/usage.md)にまとめてあります。

- [ひらがな・カタカナ・英字にする](https://github.com/YuSabo90002/libsekka/blob/master/docs/usage.md#4-ひらがなカタカナ英字にする)
- [記号と数字を打つ](https://github.com/YuSabo90002/libsekka/blob/master/docs/usage.md#5-記号と数字を打つ)
- [接頭辞・接尾辞を打つ](https://github.com/YuSabo90002/libsekka/blob/master/docs/usage.md#6-接頭辞接尾辞を打つ)
- [ヒントで候補を絞る](https://github.com/YuSabo90002/libsekka/blob/master/docs/usage.md#7-ヒントで候補を絞る)
- [単語を登録する・消す](https://github.com/YuSabo90002/libsekka/blob/master/docs/usage.md#8-単語を登録する消す)
- [Shift を減らす（SandS・sticky shift）](https://github.com/YuSabo90002/libsekka/blob/master/docs/usage.md#9-shift-を減らす)
- [キーの早見表](https://github.com/YuSabo90002/libsekka/blob/master/docs/usage.md#10-キーの早見表)
- [Alt を押しながら打つとき](https://github.com/YuSabo90002/libsekka/blob/master/docs/usage.md#alt-を押しながら打つlinux-版だけ)
