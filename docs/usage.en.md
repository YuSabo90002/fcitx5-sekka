# Using fcitx5-sekka

[日本語版 / Japanese version](usage.md)

## Try it first

Switch the fcitx5 input method to Sekka. Try typing the following.

| Type | Result |
|---|---|
| `Nihongo` Ctrl-J | 日本語 |
| `desu` Ctrl-J | です |
| `kanJi` Ctrl-J | 感じ |

- For a word you want in kanji, make **the first letter uppercase**; where hiragana is fine, type in
  lowercase. For a word with okurigana, make **the letter where the okurigana starts uppercase**.
- A converted word is committed when you simply go on typing.
- If the word is not the one you want, press Ctrl-J again. The candidate window opens: press the label
  key (`a` `s` `d` `f` `j` `k` `l`) of the candidate you want.
- To type English, do not press Ctrl-J: type the word and press Space or Enter, and it goes in exactly
  as typed.

## How it looks in fcitx5

- **The word shown before you press**: while you type romaji, the word that Ctrl-J would give right
  now is shown on the top line of the input panel, like `[日本語]`.
- **Registering a word** (Ctrl-R): the reading is shown at the input position of the application, and
  the word you are typing on the top line of the input panel.
- **Deleting from the dictionary** (Ctrl-X): the question 「辞書から消す？」 is also shown on the top
  line of the input panel.

The keys and the layout of the candidates can be changed in the fcitx5 configuration tool. See
[Configuration](settings.en.md) for the items.

## More

Everything beyond this works the same way in every version of Sekka and is described in
[Using Sekka](https://github.com/YuSabo90002/libsekka/blob/master/docs/usage.en.md).

- [Hiragana, katakana and letters](https://github.com/YuSabo90002/libsekka/blob/master/docs/usage.en.md#4-hiragana-katakana-and-letters)
- [Symbols and numbers](https://github.com/YuSabo90002/libsekka/blob/master/docs/usage.en.md#5-symbols-and-numbers)
- [Prefixes and suffixes](https://github.com/YuSabo90002/libsekka/blob/master/docs/usage.en.md#6-prefixes-and-suffixes)
- [Narrowing the candidates with a hint](https://github.com/YuSabo90002/libsekka/blob/master/docs/usage.en.md#7-narrowing-the-candidates-with-a-hint)
- [Registering and deleting words](https://github.com/YuSabo90002/libsekka/blob/master/docs/usage.en.md#8-registering-and-deleting-words)
- [Pressing Shift less (SandS and sticky shift)](https://github.com/YuSabo90002/libsekka/blob/master/docs/usage.en.md#9-pressing-shift-less)
- [Key reference](https://github.com/YuSabo90002/libsekka/blob/master/docs/usage.en.md#10-key-reference)
- [Typing with Alt held down](https://github.com/YuSabo90002/libsekka/blob/master/docs/usage.en.md#typing-with-alt-held-down-linux-versions-only)
