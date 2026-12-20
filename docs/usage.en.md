# Using fcitx5-sekka

[日本語版 / Japanese version](usage.md)

## Usage

There is no mode-switching key. The **position of the uppercase letters** in the romaji
input decides what kind of conversion happens.

| Keystrokes | Result |
|---|---|
| `kanji` + Ctrl-J | かんじ (stays hiragana) |
| `Kanji` + Ctrl-J | 漢字 |
| `kanJi` + Ctrl-J | 感じ (with okurigana) |
| `OkonaU` + Ctrl-J | 行う |
| `KAnji` + Ctrl-J | 漢字 (rescues a Shift held too long; same as `Kanji`) |

When the input starts with an uppercase letter and the part before the second uppercase letter
(the stem) has not produced a single complete kana yet (consonants only; a lone `n` also counts
as a pending consonant), that second uppercase letter is treated as lowercase. This is the same
rule as SKK (`SHIneru` is the same as `Shineru`, `NAka` as `Naka`, `KAnJi` as `KanJi`). If the
stem already has a kana, the letter starts okurigana as before (`AU` → 合う), and an input that
starts in lowercase such as `kAnji` is unchanged. The typed letters are not rewritten, so
Ctrl-L during reselection or committing the romaji as it is gives `KAnji`. There is no setting
for it.

Ctrl-J means three different things depending on the state:

- with a romaji buffer: convert and place the first candidate in the preedit (not committed yet)
- with the first candidate placed: start reselection (this is when the candidate window appears)
- during reselection: advance to the next page

Each candidate in the candidate window is labeled with a candidate selection key (the
`SelectionKeys` setting). The default is the home row of the keyboard, `a s d f j k l`, with 7
candidates per page. With the digits (`1 2 3 4 5 6 7 8 9 0`) a page holds 10 candidates. When
the candidate window opens, the first candidate of the first page is selected. The exception
is when the display was switched with Ctrl-U, Ctrl-I, Ctrl-K, Ctrl-L or Ctrl-E (see below):
then the switched candidate is selected and the window opens on the page that holds it.

The keys during reselection (while the candidate window is open) are:

| Key | Action |
|---|---|
| a label key (by default `a` `s` `d` `f` `j` `k` `l`) | commit the candidate at that position on the shown page (no newline) |
| Ctrl-J, Ctrl-N | move to the next page and select its first candidate (after the last page comes the first) |
| Ctrl-P | move to the previous page and select its first candidate (before the first page comes the last) |
| Enter, Ctrl-M | commit the selected candidate and pass Enter (Ctrl-M) to the application (a newline is inserted) |
| Esc, Ctrl-G | cancel (back to the candidate shown before reselection started) |
| BackSpace | close the candidate window, revert to the original romaji and delete its last character |
| Ctrl-A, Ctrl-U, Ctrl-I, Ctrl-K, Ctrl-L, Ctrl-E | switch to the kanji, hiragana, katakana, katakana, half-width alphabet or full-width alphabet candidate |
| Ctrl-R | start word registration (see below) |
| Ctrl-X | delete a dictionary entry (see below) |

Any key not in the table commits the selected candidate first and is then handled. Space and
`q` are not special keys either: Space commits the selected candidate with a space appended
(`Kanji` Ctrl-J Ctrl-J Space → "漢字 "), and `q` commits the selected candidate and becomes the
romaji of the next input (unlike upstream Sekka, where Space is the next candidate and `q`
cancels). A candidate can also be committed by clicking it.

The exception to keys not in the table is the hint key (the `HintKey` option, `;` by default):
when the body can take a hint, it commits nothing, closes the candidate window and adds the
hint key to the original romaji (a hint after conversion, see "Narrowing the candidates with a
hint" below).

The label keys are only unmodified lowercase letters and digits. An uppercase letter (made by
Shift, SandS or sticky shift) and a key not used as a label (a digit or another letter with the
home row, a letter with the digits) are keys not in the table: they commit the selected
candidate first and are then handled. On the last page, the label key of a position with no
candidate does nothing. With a single page, Ctrl-J, Ctrl-N and Ctrl-P select the first
candidate of that page. Moving between pages commits nothing. Esc and Ctrl-G after moving
between pages still go back to the candidate shown before reselection started. A word committed
with a label key or Enter is sent to the application at once, so a Ctrl-J right after it does
not reselect it. Outside the candidate window (while typing romaji or while the first candidate
is displayed), letters, digits, Ctrl-N, Ctrl-P and Enter work as before (Enter on the first
candidate commits it and inserts a newline). The candidates can be laid out vertically (the
default) or horizontally (the `CandidateLayout` setting).

The selection keys are a string of 1 to 10 lowercase letters, digits or symbols, and the number
of characters is the number of candidates on one page (for example `aoeuhtns` or `asdfjkl;`; see
[settings.en.md](settings.en.md)). When a symbol is a selection key, that symbol is a label key too.
A symbol selection key (such as the `;` of `asdfjkl;`) picks a candidate only while the
candidate window is open; outside the window it works as before (romaji, the `/` separator,
the symbol rules, the hint key, the sticky shift key). A symbol typed with Shift (such as `:`)
can be a selection key too. When a selection key is the same character as the hint key or the
sticky shift key, the selection comes first while the window is open (a pending sticky shift is
dropped, and a SandS Space held down types nothing when released). The hint key on the
displayed first candidate works as before. A letter selection key becomes uppercase while the
SandS Space is held or after sticky shift, so it does not pick a candidate, as before.

Right after Ctrl-J places the first candidate (the candidate window is closed), Ctrl-U
switches the display to the hiragana candidate, Ctrl-I or Ctrl-K to the katakana candidate,
Ctrl-L to the half-width alphabet candidate and Ctrl-E to the full-width alphabet candidate,
without opening the candidate window (`Kanji` Ctrl-J Ctrl-K → カンジ). Nothing is committed;
the switched word is committed by the next key (generated hiragana and katakana are not
learned). If the reading has no candidate of that kind, nothing changes. Pressing Ctrl-J next
starts reselection with the switched candidate selected. The other Ctrl + letter keys at this
point (Ctrl-A and so on) commit the displayed word and then pass the key to the application.

These five keys also work while you are typing romaji, without pressing Ctrl-J. They act as
Ctrl-J followed by the key (`Kanji` Ctrl-I → カンジ, the same as `Kanji` Ctrl-J Ctrl-I). The
switched word is committed by the next key, BackSpace goes back to the romaji, and Ctrl-J starts
reselection. If there is no candidate of that kind, nothing changes and the romaji stays as
typed. While you are typing romaji these keys do not reach the application (to send, say,
Ctrl-U to a terminal, commit first with a space or the like).

The commit of the first candidate is deferred until the next key that is not the trigger. That
is the design that makes "reselect right after committing" work without having to take back text already sent to
the application.

As of 0.5.0, `wi` / `we` produce うぃ / うぇ (they produced ゐ / ゑ up to 0.4.0). Type ゐ / ゑ
with `yi` (or `wyi`) / `wye`. Words learned or registered up to 0.4.0 under a reading that
contains ゐ / ゑ show up when you type that reading this way, not with `wi` / `we`.

Typing `/` in the middle of romaji commits the romaji typed so far as it is, without
converting it, and leaves only the `/` in the input. If you then convert the romaji typed
after it with Ctrl-J, the `/` disappears and only the part after it is converted
(`Linux/Nihongo` + Ctrl-J → Linux日本語). If you commit with any key other than Ctrl-J, the `/`
comes out as a character (`and/or` + space → and/or). A `/` typed with no romaji pending comes
out as it always did. It exists to separate Latin text from Japanese, and there is no setting
for it.

Prefixes and suffixes are typed with `>`, as in SKK. Typing `chou>` and pressing Ctrl-J shows
the candidates for the prefix reading ちょう> (the first candidate is 超). Typing the romaji of
the next word commits 超, and the following word is converted with another Ctrl-J (the prefix
and the word after it are two separate conversions). For a suffix, type `>` while a converted
word is displayed: after `Nihon` Ctrl-J shows 日本, typing `>teki` commits 日本 at the `>`, and
Ctrl-J then shows the candidates for the suffix reading >てき (the first candidate is 的), giving
日本的. Pressing Ctrl-J once more opens the candidate window for the prefix or suffix
candidates. Without Ctrl-J, a
`>` is committed as a character as it always was (`a>b` + space → a>b). The full-width ＞ is not
treated as the marker. Suffixes with okurigana and registering prefixes or suffixes with Ctrl-R
are not supported.

Each time you type romaji, the first candidate that Ctrl-J would give right now is shown on the
top line of the input panel in the form `[日本語]` (`Nihongo` → [日本語], `nihongo` → [にほんご]).
It is shown before any Ctrl-J and does not go away with time. While a consonant waits for its
vowel (the `h` of `nihongoh`, for example), the guide stays as it was before it. If you stop
typing there for about 0.4 seconds, it changes to what Ctrl-J would give for the input as it is.
When Ctrl-J would only change the width of the letters (`the`, `return` and so on), nothing is
shown. It is not shown while the first candidate is displayed, during reselection or while
registering a word. Ctrl-G or moving the focus away clears it together with the romaji typed.
There is no setting for it.

Pressing Ctrl-R during a conversion (while the first candidate is displayed or during
reselection) starts word registration. The reading is the romaji you typed, turned into kana,
and is shown at the application's input position. The word to register is built with Sekka's
own conversion (romaji input, Ctrl-J, reselection) and is shown on the top line of the input
panel. Pressing Ctrl-R again while building it registers that part as well (there is no limit
on the depth). Enter stores the (reading, word) pair in the user dictionary and commits the
word to the application; the registered word becomes the first candidate the next time you
convert that reading. Cancelling with Esc (or Ctrl-G) returns to the state right before
Ctrl-R, and moving the focus away ends registration without committing anything.
Ctrl-R also works for a conversion with okurigana (`ShiraBeru`, `kanJi`); the reading shows the
stem and the okurigana joined by `*` (しら*べる). Only the stem goes into the user dictionary: when
the word you built ends with the okurigana or with its leading part, that part is removed (調べる,
調べ and 調 all register 調). The registered word then becomes the first candidate for any input
with the same okurigana consonant (`ShiraBe`, `ShiraBeta`), and Enter commits the stem followed
by the okurigana you typed (調べる).
In the word being built, the part you are typing or converting right now is underlined (after `Ishi`
Ctrl-J `Bi`, only Bi).
While building the word to register, Ctrl-U, Ctrl-I,
Ctrl-K, Ctrl-L and Ctrl-E work the same way (also while typing romaji; only in the innermost
step when registrations are nested), and the switched word goes in at the word's cursor with the next key. The label
keys also work in the candidate window while building the word, and the chosen candidate goes in
at the word's cursor. Enter in this candidate window, as before, puts the selected candidate in
the word and finishes the registration.

Inside the word being registered, ← and → move the cursor one character at a time, and Home and
End move it to the start and the end (the same keys on the keypad work too). Typed kana and
conversion results are inserted at the cursor; BackSpace deletes the character before the
cursor and Delete the character after it. While romaji is half-typed, or while a conversion is
displayed or being reselected, these cursor keys first commit at the cursor what typing the
next character would commit (during reselection, the selected candidate), and then move
(Delete deletes the character after the cursor). For example, pressing ← right after
converting 語 commits 語 and moves the cursor before it, so converting 日本 next gives 日本語.
Outside registration these keys go to the application as before.

### Deleting a dictionary entry

Ctrl-X deletes an unwanted candidate from the dictionary. Pressing Ctrl-X while the first
candidate is displayed asks about the displayed word on the line above the input panel:
「削除 感じ（かんじ）を辞書から消す？（Enter: 消す／Esc: やめる）」. During reselection (while the
candidate window is open), Ctrl-X shows 「削除 消す候補のキーを押す（Esc: やめる）」; pressing the label
key of the candidate to delete asks the same question. Ctrl-J, Ctrl-N and Ctrl-P still move between
pages while picking. Enter (Ctrl-M) deletes and Esc (Ctrl-G) cancels. Other keys do nothing while
the question is shown. For a word with okurigana, the word has its okurigana and the reading shows the stem with `*` (感じ（かん*）).

After the deletion, the line above shows 「削除 感じ（かんじ）を辞書から消した」 (it disappears at the
next key), the word leaves the candidates and the conversion goes on. When the displayed word is
deleted, the first of the remaining candidates is displayed. When no candidate remains, the
conversion goes back to the typed romaji. The deleted word is not committed.

- A word in the user dictionary (learned or registered) is removed from the user dictionary.
- A word in the master dictionary is not rewritten. The user dictionary marks it as hidden, and it
  no longer appears among the candidates. A hidden word appears again once it is registered for
  that reading again with Ctrl-R (once it is learned).
- A candidate that is not a dictionary word, such as hiragana, katakana or alphabet (including one
  switched to with Ctrl-U and the like), cannot be deleted, and the line shows
  「削除 かんじは辞書の語ではないので消せない」.
- Ctrl-X while typing romaji or with nothing converted works as before (the typed romaji is
  committed as is and then the key goes to the application). Ctrl-X does nothing during word
  registration.

Older versions of Sekka do not read the hidden marks, so going back to one shows the hidden words
again.

While Sekka is active, a printable key typed with Alt held down is committed as the character
without Alt (it does not reach the editor's key bindings). If a preedit, a first candidate or
a reselection is still pending, the character is appended to it and committed together. Keys
that do not produce a character, such as Enter, Esc, BackSpace, Tab and the arrows, and Alt
combined with Ctrl or Super are forwarded to the application as before.

### Typing symbols

SKK's (ddskk) symbol rules that start with `z`, and the circled-number rules (`c` and a digit) of
SKKFEP's "丸数" (circled numbers) setting, are available. A rule applies only when the preedit at
Ctrl-J is exactly one key pair from the table below (for example just `z.`). Then the symbol is
the first candidate (`z.` + Ctrl-J → …), followed by the dictionary candidates whose reading is
the symbol and the full-width and half-width alphabet candidates (`ｚ．`, `z.`). As with any other
word, the first candidate is committed by the next key. With anything else before or after the
pair, no rule applies and the input converts as before. After converting another word, just type
the pair next (`kore` Ctrl-J `z.` Ctrl-J → これ…).

The corner brackets 「」 are typed with `[` and `]`, as in SKK's kana modes. `[` alone + Ctrl-J
gives 「 as the first candidate, and `]` alone gives 」. Without Ctrl-J, the ASCII `[` and `]` come
out as before. To put brackets around a word, convert the brackets and the word separately (`[`
Ctrl-J `Kagi` Ctrl-J `]` Ctrl-J → 「鍵」).

| Keystrokes | Symbol |
|---|---|
| `z,` | ‥ |
| `z.` | … |
| `z-` | 〜 |
| `z[` | 『 |
| `z]` | 』 |
| `[` | 「 |
| `]` | 」 |
| `zh` | ← |
| `zj` | ↓ |
| `zk` | ↑ |
| `zl` | → |
| `z@` | ◎ |
| `z:` | ゜ |
| `zn` | ー |
| `z/` | ・ |
| `z(` | （ |
| `z)` | ） |
| `z{` | 【 |
| `z}` | 】 |
| `z*` | ※ |
| `c1` to `c9` | ① to ⑨ |
| `c0` | ⑩ |

`(` `)` `{` `}` `*` `/` go into the preedit like romaji only right after a lone `z` (`z(` + Ctrl-J →
（), after the `/` separator too (`ka/z(` + Ctrl-J → ka（). Anywhere else they are committed the
moment they are typed, as before, and `/` works as the romaji separator described above. A symbol
chosen as the hint key (`HintKey`) or the sticky shift key (`StickyShiftKey`) keeps working as that
key even right after `z`, and cannot be used in a rule. An uppercase `Z` does not start a rule.

These rules are left out:

- `z;` (゛): `;` is the default hint key.
- `zL` (⇒): an uppercase letter decides the kind of conversion.
- `z` + space (a full-width space): Space ends and commits the word, so it cannot be part of a rule.
- `z1` to `z0`: not included (circled numbers are `c1` to `c0`).

### SandS and sticky shift

Two features reduce the Shift presses needed to type uppercase letters. Each is turned on in
the configuration (both are off by default). They are features of Sekka, so disabling the
input method (for a game, say) disables them too. Only the letters a-z get Shift; digits and
symbols never do. How long a key is held (a timeout) is never looked at.

**SandS** (the `SandS` option): while Space is held, it acts as Shift.

| Keys | Result |
|---|---|
| press Space → `k` → release Space → `anji` + Ctrl-J | 漢字 (the same as `Kanji` + Ctrl-J) |
| press and release Space alone | one space (just one, even when held down) |

A key other than a letter (a digit, a symbol, Enter, BackSpace, Ctrl-J and so on) typed while
Space is held works as usual without Shift, and releasing Space then types no space. When
Space is one of the conversion keys, pressing and releasing Space alone acts as the conversion
key. A Space pressed together with a real Shift, Ctrl, Alt or Super is not SandS.

**Sticky shift** (the `StickyShiftKey` option): the one letter after the configured key is
uppercase. Only a printable symbol (not a letter, a digit or Space) is accepted as the key;
with `semicolon` (`;`):

| Keys | Result |
|---|---|
| `;` `kanji` + Ctrl-J | 漢字 (the same as `Kanji` + Ctrl-J) |
| `;` `;` | one `;` |

After `;` and before the next key, a provisional `;` is shown in the preedit. A printable key
other than a letter (a digit or a symbol) after `;` types `;` and then that key (`;` `1` →
`;1`). A key that does not produce a character, such as Enter, Esc or Ctrl-J, also types `;`
first and then works as usual. BackSpace after `;` only cancels the sticky shift and deletes
nothing (the same as `;` + C-h in the original Sekka). When the focus moves, the provisional
`;` disappears without being committed.

### Narrowing the candidates with a hint

As with SKK's hint conversion (ddskk's skk-hint), the candidates can be narrowed with another
reading. After the romaji of the reading to convert, type the hint key (the `HintKey` option,
`;` by default) and another reading, then press Ctrl-J.
The hint key also narrows after Ctrl-J has converted (while the first candidate is shown and
during reselection).

| Keys | Result |
|---|---|
| `Kandou;aida` + Ctrl-J | 間道 (of the candidates of かんどう, those that have a character of a candidate of あいだ, such as 間) |
| `Wa;heiwa` + Ctrl-J | 和 (of the candidates of わ, those that have 平 or 和, the characters of 平和, the candidate of へいわ) |
| `Kandou` Ctrl-J `;aida` Ctrl-J | 間道 (narrowed after seeing 感動; the same candidates as `Kandou;aida` + Ctrl-J) |

- The candidates that stay: of the candidates of the reading before the first hint key (the
  body), only those that have at least one character (any character, kana included) found in a
  candidate of a headword that exactly matches the reading after it (the hint), in the master
  and the user dictionary (fuzzy search is not used). They keep the order of the body converted
  alone (`Kandou` + Ctrl-J), and no new candidate is added. The romaji of the hint is not case
  sensitive (`Kandou;Aida` is the same as `Kandou;aida`). The candidate window splits the
  narrowed candidates into pages, Ctrl-J, Ctrl-N, Ctrl-P and the label keys work within them,
  and Esc and Ctrl-G go back to the first narrowed candidate.
- When none stays: when no character is shared, when the hint reading has no headword in the
  dictionaries, when the hint is empty (`Kandou;`), when the romaji of the hint is unfinished
  (`Kandou;aid`), or when the hint has another hint key in it (`Kandou;ai;da`), the candidates
  are the same as for the body converted alone (`Kandou` + Ctrl-J).
- Where it works: only when the input starts with an uppercase letter, has no okurigana and the
  reading of the body has at least one kana. For an input that starts with a lowercase letter
  (`kandou;aida`), has okurigana (`OkonaU;aida`, `kanJi;aida`), starts with a digit (`12;34`) or
  whose body has no kana (`K;aida`), `;` is an ordinary character as before, and the result is
  the same as with `HintKey` empty.
- Display and readings: while typing, the preedit shows what was typed (`Kandou;aida`). After
  Ctrl-J, the guide shows the first narrowed candidate (`[間道]`). Learning on commit, the reading
  of a word registration with Ctrl-R while reselecting, and Ctrl-U, Ctrl-I and Ctrl-K right after
  Ctrl-J use the reading of the body (かんどう) only; neither the hint reading nor the joined
  reading goes into the user dictionary. Ctrl-L (half-width alphabet) while reselecting gives
  `Kandou;aida`, and BackSpace goes back to the romaji `Kandou;aid`.
- The `HintKey` option: `semicolon` (`;`) by default. Only a printable symbol is accepted;
  letters, digits, Space, `-` (the long vowel mark), `/` (the romaji separator) and `>` (the
  prefix and suffix mark) cannot be chosen. When it is empty or a key that cannot be chosen,
  narrowing does not work. When it is the same key as `StickyShiftKey`, sticky shift comes first
  and narrowing does not work (to use both, give them different keys; for example, set
  `HintKey` to `colon` (`:`)).
- A hint after conversion: when the hint key is pressed after Ctrl-J has placed the first
  candidate (`Kandou` Ctrl-J → 感動) or during reselection (while the candidate window is open),
  the shown word (the selected candidate) is not committed; the candidate window closes and the
  input goes back to the original romaji with the hint key added (`Kandou;`). Typing the hint
  reading and pressing Ctrl-J then gives the same candidates as typing it before conversion
  (`Kandou;aida` + Ctrl-J), so `Kandou` Ctrl-J `;aida` Ctrl-J gives 間道. The same holds after
  moving to another page during reselection, while the second or a later candidate is
  selected, and after switching the display with Ctrl-U, Ctrl-I or Ctrl-K right after Ctrl-J;
  letters after the hint key do not act as labels but are romaji. For a body after a `/`
  separator (`Linux/Nihongo` Ctrl-J), the committed `Linux` is not brought back; the hint key is
  added to the remaining `/Nihongo`. When none stays, and the display, guide, learning and
  Ctrl-R reading, it works as when typed before conversion ("When none stays" and "Display and
  readings" above).
- Canceling a hint after conversion: while typing after the hint key (`Kandou;ai`), Esc and
  Ctrl-G go back to the display before the hint key was pressed (感動 from the first candidate,
  感動, the first candidate before reselection started, from reselection, and the switched
  display such as カンドウ after Ctrl-U, Ctrl-I or Ctrl-K). Nothing is committed and Esc is not
  passed to the application. Esc after going back works as Esc on the shown first candidate.
  BackSpace deletes one character at a time (`Kandou;ai` → `Kandou;a` → `Kandou;` → `Kandou`);
  once the hint key is deleted, the way back is forgotten, and Esc commits `Kandou` as it is and
  passes Esc to the application, as while typing romaji.
- Where a hint after conversion works, and focus: only after converting a body that can take a
  hint ("Where it works" above). After Ctrl-J has converted an input that starts with a
  lowercase letter (`kandou`), has okurigana (`OkonaU`) or is a suffix (`Nihon` Ctrl-J
  `>teki`), and when the hint key is the same key as `StickyShiftKey`, the hint key commits the
  shown word first and is then handled, as before. If the input method is switched or the
  application resets the input while typing after the hint key, the display before the hint key
  was pressed (感動) is committed (`Kandou;ai` is not). When focus moves to another application,
  nothing is committed, as with the shown first candidate.
