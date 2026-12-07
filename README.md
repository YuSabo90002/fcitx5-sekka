# fcitx5-sekka

[fcitx5](https://github.com/fcitx/fcitx5) で [Sekka](https://github.com/kiyoka/sekka)
（石火）の入力方式を使うためのインプットメソッドアドオン。

変換エンジンは [libsekka](https://github.com/YuSabo90002/libsekka) を用いる。

[English version](README.en.md)

## 操作

モード切替のキーは無い。ローマ字入力の**大文字の位置**が変換の種類を決める。

| 打鍵 | 結果 |
|---|---|
| `kanji` + Ctrl-J | かんじ（ひらがなのまま） |
| `Kanji` + Ctrl-J | 漢字 |
| `kanJi` + Ctrl-J | 感じ（送り仮名付き） |
| `OkonaU` + Ctrl-J | 行う |
| `KAnji` + Ctrl-J | 漢字（Shift を押しすぎたときの救済。`Kanji` と同じ） |

先頭が大文字で、2つ目の大文字より前の部分（語幹）からかながまだ1文字もできていない
（子音だけ。単独の `n` も未確定の子音として扱う）とき、その2つ目の大文字は小文字として扱う。
SKK と同じ規則である（`SHIneru` は `Shineru`、`NAka` は `Naka`、`KAnJi` は `KanJi` と同じ）。
語幹にかなが1文字以上あれば従来どおり送り仮名になり（`AU` → 合う）、先頭が小文字の `kAnji` は
変わらない。打った文字は書き換えないので、選び直しの Ctrl-L やローマ字のままの確定では
`KAnji` が出る。設定項目は無い。

Ctrl-J は状態によって3つの意味を持つ。

- ローマ字バッファがあるとき: 変換して第1候補をプリエディットに置く（まだ確定しない）
- 第1候補が置かれている状態: 選び直しを開始する（ここで初めて候補ウィンドウが出る）
- 選び直し中: 次のページへ進む

候補ウィンドウの各候補には、候補を選ぶキー（設定の `SelectionKeys`）のラベルが付く。既定は
キーボードの中段の `a s d f j k l` で、1ページに7件ずつ出る。数字（`1 2 3 4 5 6 7 8 9 0`）に
すると1ページに10件ずつ出る。候補ウィンドウを開いたときは1ページ目の先頭の候補を選んでいる。
ただし、Ctrl-J で第1候補を置いた直後に Ctrl-U・Ctrl-I・Ctrl-K で表示を替えてから開いたときは
（後述）、替えた候補を選び、その候補のあるページを開く。

選び直し中（候補ウィンドウが開いている間）のキーは次のとおり。

| キー | 働き |
|---|---|
| ラベルのキー（既定 `a` `s` `d` `f` `j` `k` `l`） | 表示中のページのその位置の候補を確定する（改行は入らない） |
| Ctrl-J・Ctrl-N | 次のページへ移り、その先頭の候補を選ぶ（最後のページの次は最初のページ） |
| Ctrl-P | 前のページへ移り、その先頭の候補を選ぶ（最初のページの前は最後のページ） |
| Enter・Ctrl-M | 選んでいる候補を確定し、Enter（Ctrl-M）をアプリへ渡す（改行が入る） |
| Esc・Ctrl-G | 取消（選び直しを始める前の候補に戻る） |
| BackSpace | 候補ウィンドウを閉じ、元のローマ字に戻して最後の1文字を消す |
| Ctrl-A・Ctrl-U・Ctrl-I・Ctrl-K・Ctrl-L・Ctrl-E | 漢字・ひらがな・カタカナ・カタカナ・半角英字・全角英字の候補へ切り替える |
| Ctrl-R | 単語登録に入る（後述） |

表に無いキーは、選んでいる候補を確定してから入る。スペースと `q` も特別なキーではない。
スペースは選んでいる候補の後ろに空白を付けて確定し（`Kanji` Ctrl-J Ctrl-J スペース → 「漢字 」）、
`q` は選んでいる候補を確定して次の入力のローマ字になる（本家 Sekka のスペースの次候補・`q` の
取消とは違う）。候補のクリックでも確定できる。

ただし、ヒントのキー（設定の `HintKey`、既定は `;`）は表に無いキーの例外で、ヒントを付けられる
本体のときは確定せず、候補ウィンドウを閉じて元のローマ字にヒントのキーを足す（後述「ヒントによる
候補の絞り込み」の変換した後のヒント）。

ラベルのキーは修飾キーの無い小文字の英字・数字だけで、大文字（Shift・SandS・sticky shift で
大文字になったもの）とラベルに使っていないキー（中段のときの数字やほかの英字、数字のときの英字）は
表に無いキーとして、選んでいる候補を確定してから入る。最後のページで候補の無い位置のラベルの
キーは何もしない。ページが1つしかないときの Ctrl-J・Ctrl-N・Ctrl-P は、そのページの先頭の候補を
選ぶ。ページを移っても何も確定しない。ページを移った後の Esc・Ctrl-G も、選び直しを始める前の
候補に戻る。ラベルのキーや Enter で確定した語はすぐアプリへ送られるので、続けて Ctrl-J を押しても
選び直しにはならない。候補ウィンドウの外（ローマ字の入力中・第1候補の表示中）の英字・数字・
Ctrl-N・Ctrl-P・Enter の働きは変わらない（第1候補の表示中の Enter は第1候補を確定して改行する）。
候補は縦（既定）か横に並べられる（設定の `CandidateLayout`）。

Ctrl-J で第1候補を置いた直後（候補ウィンドウは閉じている）は、Ctrl-U でひらがなの候補に、
Ctrl-I・Ctrl-K でカタカナの候補に、候補ウィンドウを開かずに表示が替わる（`Kanji` Ctrl-J Ctrl-K →
カンジ）。何も確定せず、替わった語は次のキーで確定する（生成したひらがな・カタカナは学習しない）。
その読みに目当ての種類の候補が無ければ何も変えない。続けて Ctrl-J を押すと、替わった候補を選んだ
状態で選び直しが始まる。このときのほかの Ctrl＋英字（Ctrl-A・Ctrl-L・Ctrl-E など）は、表示中の語を
確定してからアプリへ渡す。

第1候補の確定はトリガー以外の次のキーまで遅延する。これは「確定直後の選び直し」を、アプリへ
送った文字列を取り返さずに成立させるための設計である。

ローマ字の `wi` / `we` は 0.5.0 から「うぃ」「うぇ」になる（0.4.0 までは「ゐ」「ゑ」）。
「ゐ」「ゑ」は `yi`（または `wyi`）／`wye` で打つ。0.4.0 までに「ゐ」「ゑ」を含む読みで
学習・登録した語は、`wi` / `we` ではなくこの打ち方で読みを打つと候補に出る。

ローマ字を打っている途中で `/` を打つと、それまでのローマ字は変換せずにそのまま確定し、
`/` だけが入力中に残る。続けて打ったローマ字を Ctrl-J で変換すると、`/` は消えて後ろだけが
変換される（`Linux/Nihongo` + Ctrl-J → Linux日本語）。Ctrl-J 以外のキーで確定すると、`/` は
文字として出る（`and/or` + 空白 → and/or）。ローマ字を打っていないときの `/` は、これまでどおり
そのまま出る。英字と日本語を区切るためのもので、設定項目は無い。

接頭辞・接尾辞は SKK と同じく `>` を付けて打つ。`chou>` を打って Ctrl-J を押すと、接頭辞の読み
「ちょう>」の候補（第1候補「超」）が出る。続けて次の語のローマ字を打つと「超」が確定するので、
後ろの語はもう一度 Ctrl-J で変換する（接頭辞と後ろの語は2回の変換に分ける）。接尾辞は、変換した語が
表示されているときに `>` を打つ。`Nihon` Ctrl-J で「日本」を出してから `>teki` を打つと、`>` を
打った時点で「日本」が確定し、Ctrl-J で接尾辞の読み「>てき」の候補（第1候補「的」）が出る
（日本的）。もう一度 Ctrl-J を押すと、接頭辞・接尾辞の候補の候補ウィンドウが開く。Ctrl-J を押さなければ、`>` は
これまでどおり文字のまま確定する（`a>b` + 空白 → a>b）。全角の「＞」は印にならない。送り仮名付きの
接尾辞と、Ctrl-R での接頭辞・接尾辞の登録には対応していない。

Ctrl-J を押してから30秒の間は、ローマ字を打つたびに、いま Ctrl-J を押したら出る第1候補が
入力パネルの上の行に `[日本語]` の形で出る（`Nihongo` → [日本語]、`nihongo` → [にほんご]）。
第1候補の表示中と選び直し中は出ない。30秒は Ctrl-J を押すたびに戻る。30秒たつか、Ctrl-G を
押すか、フォーカスが移ると消え、次に Ctrl-J を押すまで出ない。Ctrl-G のほかの働き（ローマ字を
そのまま確定する、選び直しを取り消す）は変わらない。設定項目は無い。

変換中（第1候補の表示中・選び直し中）に Ctrl-R を押すと、単語登録に入る。読みは打ったローマ字を
かなにしたもので、アプリの入力位置に出る。登録する単語は Sekka 自身の変換（ローマ字入力・Ctrl-J・
選び直し）で組み立て、入力パネルの上の行に出る。組み立てている途中でまた Ctrl-R を押すと、
その語の登録に入れる（段数に制限は無い）。Enter を押すと（読み, 単語）がユーザー辞書に入り、
単語がアプリへ確定する。登録した語は、次にその読みを変換したときの第1候補になる。Esc（または
Ctrl-G）で取り消すと Ctrl-R を押す直前の状態へ戻り、フォーカスが移ると何も出さずに終わる。
送り仮名付きの変換では Ctrl-R は何もしない。登録する単語を組み立てる段でも、Ctrl-J の直後の
Ctrl-U・Ctrl-I・Ctrl-K は同じに働き（入れ子ではいちばん内側の段だけ）、替わった語は次のキーで
単語のカーソルの位置に入る。単語を組み立てる段の候補ウィンドウでもラベルのキーが使え、選んだ
候補が単語のカーソルの位置に入る。この候補ウィンドウの Enter は、これまでどおり選んでいる候補を
単語に入れて登録を終える。

登録する単語の中では、← と → でカーソルを1文字ずつ、Home と End で先頭と末尾へ動かせる（テンキーの
同じキーも使える）。打ったかなや変換の結果はカーソルの位置に入り、BackSpace はカーソルの前の
1文字を、Delete はカーソルの後ろの1文字を消す。ローマ字の打ちかけや変換の表示・選び直しの間に
これらのカーソルキーを押すと、次の字を打ったときと同じもの（選び直しの間は選んでいる候補）をまず
カーソルの位置に確定し、それから動く（Delete はカーソルの後ろの1文字を消す）。例えば「語」を
変換した直後に ← を押すと「語」が確定してカーソルがその手前に移り、続けて「日本」を変換すると
「日本語」になる。登録していないときのこれらのキーは、これまでどおりアプリへ渡る。

Sekka が有効な間、Alt を押したまま印字できるキーを打つと、Alt を外した文字として確定する
（エディタのキー割り当てには届かない）。プリエディット・第1候補・選び直しの候補が残っていれば、
その末尾に連結して確定する。Enter・Esc・BackSpace・Tab・矢印など文字にできないキーと、
Ctrl や Super が重なった Alt は、これまでどおりアプリへ転送する。

### SandS と sticky shift

大文字を打つための Shift を減らす機能が2つある。どちらも設定で ON にする（既定は OFF）。
Sekka の機能なので、IM を無効にすれば（ゲームなど）どちらも効かなくなる。Shift を掛けるのは
英字 a〜z だけで、数字・記号には掛けない。押している時間（タイムアウト）は見ない。

**SandS**（設定の `SandS`）: スペースを押している間はスペースが Shift になる。

| 打鍵 | 結果 |
|---|---|
| スペースを押す → `k` → スペースを離す → `anji` + Ctrl-J | 漢字（`Kanji` + Ctrl-J と同じ） |
| スペースだけを押して離す | スペースが1つ入る（押しっぱなしでも1つ） |

スペースを押している間に英字以外（数字・記号・Enter・BackSpace・Ctrl-J など）を打つと、そのキーは
Shift なしでいつもどおり働き、スペースを離してもスペースは出ない。変換キーにスペースを入れている
ときは、スペースだけを押して離すと変換キーとして働く。本物の Shift・Ctrl・Alt・Super と一緒に押した
スペースは SandS にならない。

**sticky shift**（設定の `StickyShiftKey`）: 設定したキーの次の英字1文字が大文字になる。
キーは印字できる記号（英数字・スペース以外）だけを受け付け、`semicolon`（`;`）なら次のとおり。

| 打鍵 | 結果 |
|---|---|
| `;` `kanji` + Ctrl-J | 漢字（`Kanji` + Ctrl-J と同じ） |
| `;` `;` | `;` が1つ入る |

`;` を押して次を打つ前は、プリエディットに `;` が仮に出る。`;` の次に英字以外の印字キー（数字・
記号）を打つと、`;` を入れてからそのキーが入る（`;` `1` → `;1`）。Enter・Esc・Ctrl-J など文字に
ならないキーも、`;` を入れてからいつもどおり働く。`;` の次の BackSpace は sticky を取り消すだけで、
何も消さない（本家 Sekka の `;` + C-h と同じ）。フォーカスが移ると、仮に出ていた `;` は確定せずに
消える。

### ヒントによる候補の絞り込み

SKK のヒント変換（ddskk の skk-hint）と同じく、候補をほかの読みで絞り込める。変換したい読みの
ローマ字に続けて、ヒントのキー（設定の `HintKey`、既定は `;`）と別の読みを打って Ctrl-J を押す。
Ctrl-J で変換した後（第1候補の表示中・選び直し中）にヒントのキーを押しても絞り込める。

| 打鍵 | 結果 |
|---|---|
| `Kandou;aida` + Ctrl-J | 間道（かんどうの候補のうち、あいだの候補「間」などの字を持つもの） |
| `Wa;heiwa` + Ctrl-J | 和（わの候補のうち、へいわの候補「平和」の字「平」「和」のどちらかを持つもの） |
| `Kandou` Ctrl-J `;aida` Ctrl-J | 間道（感動を見てから絞り込む。`Kandou;aida` + Ctrl-J と同じ候補） |

- 残る候補: 最初のヒントのキーより前の読み（本体）の候補のうち、後ろの読み（ヒント）とぴったり
  一致する見出しの候補（マスター辞書とユーザー辞書。あいまい検索は使わない）のどれかに含まれる字
  （かなを含むすべての字）を1文字でも持つものだけが残る。並びは本体だけを変換したとき
  （`Kandou` + Ctrl-J）の順のままで、新しい候補は加わらない。ヒントのローマ字の大文字と小文字は
  区別しない（`Kandou;Aida` は `Kandou;aida` と同じ）。候補ウィンドウは絞り込んだ候補をページに
  分け、Ctrl-J・Ctrl-N・Ctrl-P とラベルのキーはその中で働き、Esc・Ctrl-G は絞り込んだ第1候補に戻る。
- 0件のとき: 重なる字が無い、ヒントの読みの見出しが辞書に無い、ヒントが空（`Kandou;`）、
  ヒントのローマ字が打ちかけ（`Kandou;aid`）、ヒントにもう1つ区切りがある（`Kandou;ai;da`）の
  どれでも、本体だけを変換したとき（`Kandou` + Ctrl-J）と同じ候補になる。
- 働く範囲: 先頭が大文字で送り仮名が無く、本体の読みにかなが1文字以上あるときだけ働く。先頭が
  小文字（`kandou;aida`）、送り仮名あり（`OkonaU;aida`・`kanJi;aida`）、数字で始まる（`12;34`）、
  本体の読みにかなが無い（`K;aida`）入力では、`;` はこれまでどおりの文字で、結果は `HintKey` を
  空にしたときと同じ。
- 表示と読み: 打っている途中のプリエディットには打ったとおり（`Kandou;aida`）が出る。Ctrl-J を
  押した後のガイドには絞り込んだ後の第1候補（`[間道]`）が出る。確定したときの学習、選び直し中の
  Ctrl-R の単語登録の読み、Ctrl-J 直後の Ctrl-U・Ctrl-I・Ctrl-K は本体の読み（かんどう）だけを使い、
  ヒントの読みやつながった読みはユーザー辞書に入らない。選び直し中の Ctrl-L（半角英字）は
  `Kandou;aida` を出し、BackSpace はローマ字 `Kandou;aid` に戻す。
- 設定の `HintKey`: 既定は `semicolon`（`;`）。印字できる記号だけを受け付け、英字・数字・空白・
  `-`（長音）・`/`（ローマ字の区切り）・`>`（接頭辞・接尾辞の印）は選べない。空や選べないキーの
  ときは絞り込みは働かない。`StickyShiftKey` と同じキーにしたときは sticky shift を優先し、
  絞り込みは働かない（両方を使うときは別のキーにする。たとえば `HintKey` を `colon`（`:`）にする）。
- 変換した後のヒント: Ctrl-J で第1候補を置いた後（`Kandou` Ctrl-J → 感動）と選び直し中（候補
  ウィンドウが開いている間）にヒントのキーを押すと、表示中の語（選んでいる候補）を確定せずに候補
  ウィンドウを閉じ、元のローマ字にヒントのキーを足した入力（`Kandou;`）に戻る。続けてヒントの読みを
  打って Ctrl-J を押すと、変換する前に打ったとき（`Kandou;aida` + Ctrl-J）と同じ候補になる
  （`Kandou` Ctrl-J `;aida` Ctrl-J → 間道）。選び直しでページを移った後、2つ目以降の候補を選んでいる
  とき、Ctrl-J 直後に Ctrl-U・Ctrl-I・Ctrl-K で表示を替えた後も同じで、ヒントのキーの後の英字は
  ラベルとして働かずローマ字になる。`/` で区切った後の本体（`Linux/Nihongo` Ctrl-J）では、確定済みの
  `Linux` は戻さず、残っていた `/Nihongo` にヒントのキーを足す。0件のときと、表示・ガイド・学習・
  Ctrl-R の読みは、変換する前に打ったときと同じ（上の「0件のとき」「表示と読み」）。
- 変換した後のヒントの取消: ヒントのキーの後を打っている途中（`Kandou;ai`）の Esc・Ctrl-G は、
  ヒントのキーを押す前の表示に戻る（第1候補の表示からなら 感動、選び直しからなら選び直しを始める前の
  第1候補 感動、Ctrl-U・Ctrl-I・Ctrl-K で替えていたなら替えた表示 カンドウ など）。何も確定せず、
  Esc はアプリへ渡らない。戻った後の Esc は、第1候補の表示の Esc と同じに働く。BackSpace は1文字ずつ
  消し（`Kandou;ai` → `Kandou;a` → `Kandou;` → `Kandou`）、ヒントのキーを消した後は戻り先を覚えて
  おらず、Esc はローマ字の入力中と同じく `Kandou` を文字のまま確定して Esc をアプリへ渡す。
- 変換した後のヒントの働く範囲とフォーカス: ヒントを付けられる本体（上の「働く範囲」）を変換した
  ときだけ働く。先頭が小文字（`kandou`）・送り仮名あり（`OkonaU`）・接尾辞（`Nihon` Ctrl-J `>teki`）を
  Ctrl-J で変換した後と、`StickyShiftKey` と同じキーにしたときは、ヒントのキーはこれまでどおり表示中の
  語を確定してから入る。ヒントのキーの後を打っている途中で、入力メソッドの切り替えやアプリからの
  リセットがあると、ヒントのキーを押す前の表示（感動）が確定する（`Kandou;ai` は出さない）。別の
  アプリへフォーカスが移ったときは、第1候補の表示と同じく何も確定しない。

## インストール

ビルド済みのものは Linux の x86_64 向けだけで、Nix（flake）か、GitHub Release の .deb・.rpm で
入れる。どちらもマスター辞書（`master-dict.db`）を含むので、辞書を別に用意しなくてよい。
辞書の出典とライセンスは「ライセンス」の節を参照。

### Nix・NixOS

このリポジトリの flake の `packages.x86_64-linux.default` がアドオンと辞書を出す
（`lib/fcitx5/sekka.so`、`share/fcitx5/` の `sekka.conf`、`share/fcitx5/sekka/master-dict.db`）。
`packages.x86_64-linux.fcitx5-with-sekka` は Sekka を組み込んだ fcitx5（NixOS の
`i18n.inputMethod.fcitx5.addons` と同じ wrapper）。x86_64-linux 以外のシステムには出力が無い。

```sh
nix profile install github:YuSabo90002/fcitx5-sekka
```

新しい Nix では `nix profile install` の代わりに `nix profile add` でもよい。ディストリの
fcitx5 ではなく Nix の fcitx5 ごと入れるときは `github:YuSabo90002/fcitx5-sekka#fcitx5-with-sekka`
を入れる。インストールせずに
ビルドだけするなら次を打つ（結果は `./result` に出る）。

```sh
nix build github:YuSabo90002/fcitx5-sekka
```

NixOS では、システムの flake の入力に足して `i18n.inputMethod.fcitx5.addons` に入れる。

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

`nixos-rebuild switch` の後にログインし直し、fcitx5 の設定で Sekka を足す。辞書は
`XDG_DATA_DIRS` から見つかるので、辞書パスの設定は要らない（「辞書の探索」を参照）。

### Cachix のバイナリキャッシュ

公開リポジトリの CI は、`master` と `v*` のタグのビルド結果を Cachix の公開キャッシュ `sekka`
（<https://sekka.cachix.org>）に載せている。キャッシュを使うと、Rust の libsekka と辞書を手元で
ビルドせずに済む。Cachix の CLI を使うなら次を打つ（キャッシュの URL と公開鍵が Nix の設定に
書き足される）。

```sh
cachix use sekka
```

NixOS では設定に書く。公開鍵の値は <https://sekka.cachix.org> のページに出ているものを
そのまま写す。

```nix
nix.settings.substituters = [ "https://sekka.cachix.org" ];
nix.settings.trusted-public-keys = [ "<https://sekka.cachix.org に出ている公開鍵>" ];
```

- キャッシュを使うことは、その公開鍵で署名されたビルド結果を、手元でビルドし直さずにそのまま
  入れることを意味する。この鍵を信頼できるときだけ足す。
- 自分を Nix の `trusted-users` に足すことや `accept-flake-config` を有効にすることは勧めない。
  `trusted-users` への追加は実質 root を渡すことになり、`accept-flake-config` は flake が Nix の
  設定を書き換えるのを確かめずに受け入れる。この flake は `nixConfig` を持たないので、どちらも
  要らない。
- キャッシュが効くのは、この flake の `flake.lock` が固定した nixpkgs でビルドするときだけ。
  `inputs.sekka.inputs.nixpkgs.follows` などで Sekka の nixpkgs を自分のものに差し替えると、
  CI のビルド結果と別物になってキャッシュが効かず、手元で Rust（libsekka）と辞書のビルドが走る。

### Debian 系・Red Hat 系（GitHub Release）

公開リポジトリに `v*` のタグを付けると、CI がその版の GitHub Release を作り、パッケージを
添付する。パッケージがあるのは、fcitx5 が 5.1.13 以降の次の版だけ。

| ディストリ | libsekka（[Releases](https://github.com/YuSabo90002/libsekka/releases)） | fcitx5-sekka（[Releases](https://github.com/YuSabo90002/fcitx5-sekka/releases)） |
|---|---|---|
| Ubuntu 26.04 LTS | `libsekka_<libsekka の版>-1.ubuntu26.04_amd64.deb` | `fcitx5-sekka_<fcitx5-sekka の版>-1.ubuntu26.04_amd64.deb` |
| Fedora 44 | `libsekka-<libsekka の版>-1.fc44.x86_64.rpm` | `fcitx5-sekka-<fcitx5-sekka の版>-1.fc44.x86_64.rpm` |
| Fedora 45 | `libsekka-<libsekka の版>-1.fc45.x86_64.rpm` | `fcitx5-sekka-<fcitx5-sekka の版>-1.fc45.x86_64.rpm` |

libsekka と fcitx5-sekka の版の番号は別々で、そろっているとは限らない。fcitx5-sekka のパッケージは、
それが求める版の libsekka（同じマイナー版の中でそれ以上）のパッケージに依存する（例: fcitx5-sekka
`0.13.0` は libsekka `0.13.0` 以上 `0.14` 未満を求める）。fcitx5-sekka の Release から自分の版の
パッケージを取り、求める libsekka の版をその依存で確かめてから、libsekka の Release からその範囲の
版（ふつうは範囲の中で一番新しい版）のパッケージを取る。

```sh
dpkg-deb -f ./fcitx5-sekka_<fcitx5-sekka の版>-1.ubuntu26.04_amd64.deb Depends
rpm -qpR ./fcitx5-sekka-<fcitx5-sekka の版>-1.fc44.x86_64.rpm | grep libsekka
```

範囲の外の libsekka を一緒に入れようとすると apt・dnf が拒む。各 Release には、添付したパッケージすべての SHA256 を
`sha256sum` の形式で並べた `SHA256SUMS` も付いている。パッケージは署名しておらず、パッケージの
リポジトリからも配っていないので、入れる前にパッケージを取ったディレクトリで確かめる（2つの
Release の `SHA256SUMS` は同じ名前なので、別のディレクトリに取るか、片方を確かめてから次を取る）。

```sh
sha256sum -c --ignore-missing SHA256SUMS
```

確かめたら2つを一緒に入れる（Fedora 45 では `fc44` を `fc45` に読み替える）。

```sh
sudo apt install ./libsekka_<libsekka の版>-1.ubuntu26.04_amd64.deb ./fcitx5-sekka_<fcitx5-sekka の版>-1.ubuntu26.04_amd64.deb
```

```sh
sudo dnf install ./libsekka-<libsekka の版>-1.fc44.x86_64.rpm ./fcitx5-sekka-<fcitx5-sekka の版>-1.fc44.x86_64.rpm
```

入れたら fcitx5 を再起動し、fcitx5 の設定で Sekka を足す。辞書は
`/usr/share/fcitx5/sekka/master-dict.db` に入り、その出典とライセンスは
`/usr/share/doc/fcitx5-sekka/LICENSE.dictionary` に入る。リポジトリから配っていないので、
新しい版は自動では届かない。更新するときは新しい Release から取り直して同じように入れる
（新しい fcitx5-sekka が求める libsekka の版も確かめる）。libsekka が同じマイナー版の中の新しい版
（パッチ版）を出したときは、libsekka だけを入れ替えてよい。

### パッケージの無い版

次の版にはパッケージを作らない。

- Debian 13（trixie）・Debian 12（bookworm）: fcitx5 が 5.1.13 より古い。
- Ubuntu 24.04 LTS・Ubuntu 22.04 LTS: fcitx5 が 5.1.13 より古い。
- RHEL 8・9・10（EPEL を含む）: fcitx5 のパッケージが無い。
- x86_64 以外のアーキテクチャ。

fcitx5 が 5.1.13 以降のほかのディストリ（Arch Linux・openSUSE Tumbleweed・Debian testing など）
では、下の「ビルド」の節のとおりソースからビルドする。

## 依存

- fcitx5 5.1.13 以降（辞書を新しい `StandardPaths` API で探すため。`FCITX_ADDON_FACTORY_V2` にも 5.1.12 以降が要る。Ubuntu 24.04 の 5.1.2 では足りない）
- libsekka（pkg-config の `sekka`）
- CMake 3.13 以降、C++20 コンパイラ
- gettext
- GoogleTest（`-DENABLE_TEST=ON` のときのみ）
- 通知（任意）: fcitx5 の notifications アドオン。辞書の読み込みに失敗したときの通知に使う

## ビルド

libsekka を先にインストールする。libsekka のリポジトリ（チェックアウト）の根で次を打つ。

```sh
cargo cinstall --release --prefix=/usr --libdir=lib
```

続いてアドオンをビルドする。fcitx5-sekka のリポジトリ（チェックアウト）の根で次を打つ。

```sh
cmake -S . -B build -DENABLE_TEST=ON
cmake --build build
(cd build && ctest)
sudo cmake --install build
```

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

## 設定

fcitx5 の設定ツール（`fcitx5-configtool`）から変更できる。

| 項目 | 既定値 |
|---|---|
| 辞書パス | 空（自動で探す。「辞書の探索」を参照） |
| ユーザー辞書パス | 空（`$XDG_DATA_HOME/fcitx5/sekka/user-dict.db`、未設定なら `~/.local/share/fcitx5/sekka/user-dict.db`） |
| 変換キー | `Control+j` |
| SandS（`SandS`） | OFF |
| sticky shift のキー（`StickyShiftKey`） | 空（sticky shift は OFF） |
| ヒントのキー（`HintKey`） | `semicolon`（`;`） |
| 候補を選ぶキー（`SelectionKeys`） | `asdfjkl`（中段の `a s d f j k l`、1ページ7件）。`1234567890`（数字、1ページ10件）も選べる |
| 候補の並び（`CandidateLayout`） | `Vertical`（縦）。`Horizontal`（横）も選べる |

辞書パスの変更は fcitx5 を再起動せずに反映される。空に戻すと探索に切り替わる。
SandS と sticky shift のキー、ヒントのキーの変更も、再起動せずにすぐ効く。候補を選ぶキーと
候補の並びの変更は、再起動せずに次に開く候補ウィンドウから効く。

## ライセンス

GPL-3.0-or-later。詳細は [LICENSE](LICENSE)。

パッケージ（Nix の flake・GitHub Release の .deb・.rpm）が含むマスター辞書 `master-dict.db` は、
辞書データ SKK-JISYO.L（<https://github.com/skk-dev/dict>、コミットは `cmake/FetchSkkJisyo.cmake`
で固定）から生成した派生物で、SKK-JISYO.L と同じ GPL-2.0 以降で配る。辞書の出典とライセンスは、
Nix のパッケージでは `share/doc/fcitx5-sekka/DICTIONARY`、.deb・.rpm では
`/usr/share/doc/fcitx5-sekka/LICENSE.dictionary` に入る。
