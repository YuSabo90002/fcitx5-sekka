# fcitx5-sekka の設定

[English version](settings.en.md)

## 設定

fcitx5 の設定ツール（`fcitx5-configtool`）から変更できる。

| 項目 | 既定値 |
|---|---|
| 辞書パス | 空（自動で探す。[dictionary.md](dictionary.md#辞書の探索) の「辞書の探索」を参照） |
| ユーザー辞書パス | 空（`$XDG_DATA_HOME/fcitx5/sekka/user-dict.db`、未設定なら `~/.local/share/fcitx5/sekka/user-dict.db`） |
| 変換キー | `Control+j` |
| SandS（`SandS`） | OFF |
| sticky shift のキー（`StickyShiftKey`） | 空（sticky shift は OFF） |
| ヒントのキー（`HintKey`） | `semicolon`（`;`） |
| 候補を選ぶキー（`SelectionKeys`） | `asdfjkl`（中段の `a s d f j k l`、1ページ7件）。文字列で、英小文字・数字・記号（大文字とスペース以外）を1〜10文字、重ねずに書く。並びがラベルの順、文字数が1ページの件数。例 `asdfjkl`・`1234567890`・`aoeuhtns`・`asdfjkl;`。正しくなければ `asdfjkl` を使い、通知で知らせる |
| 候補の並び（`CandidateLayout`） | `Vertical`（縦）。`Horizontal`（横）も選べる |

辞書パスの変更は fcitx5 を再起動せずに反映される。空に戻すと探索に切り替わる。
SandS と sticky shift のキー、ヒントのキーの変更も、再起動せずにすぐ効く。候補を選ぶキーと
候補の並びの変更は、再起動せずに次に開く候補ウィンドウから効く。
