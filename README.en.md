# fcitx5-sekka

An input method addon for using the [Sekka](https://github.com/kiyoka/sekka) input style in
[fcitx5](https://github.com/fcitx/fcitx5).

The conversion engine is [libsekka](https://github.com/YuSabo90002/libsekka).

[日本語版 / Japanese version](README.md)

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
is when the display was switched with Ctrl-U, Ctrl-I or Ctrl-K right after Ctrl-J placed the
first candidate (see below): then the switched candidate is selected and the window opens on
the page that holds it.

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

Right after Ctrl-J places the first candidate (the candidate window is closed), Ctrl-U
switches the display to the hiragana candidate and Ctrl-I or Ctrl-K to the katakana
candidate, without opening the candidate window (`Kanji` Ctrl-J Ctrl-K → カンジ). Nothing is
committed; the switched word is committed by the next key (generated hiragana and katakana are
not learned). If the reading has no candidate of that kind, nothing changes. Pressing Ctrl-J
next starts reselection with the switched candidate selected. The other Ctrl + letter keys at
this point (Ctrl-A, Ctrl-L, Ctrl-E and so on) commit the displayed word and then pass the key
to the application.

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

For 30 seconds after Ctrl-J, each time you type romaji, the first candidate that Ctrl-J would
give right now is shown on the top line of the input panel in the form `[日本語]` (`Nihongo` →
[日本語], `nihongo` → [にほんご]). It is not shown while the first candidate is displayed or
during reselection. The 30 seconds start over each time you press Ctrl-J. The guide disappears
when the 30 seconds run out, when you press Ctrl-G, or when the focus moves away, and does not
appear again until the next Ctrl-J. Ctrl-G's other effects (committing the romaji as it is,
cancelling a reselection) are unchanged. There is no setting for it.

Pressing Ctrl-R during a conversion (while the first candidate is displayed or during
reselection) starts word registration. The reading is the romaji you typed, turned into kana,
and is shown at the application's input position. The word to register is built with Sekka's
own conversion (romaji input, Ctrl-J, reselection) and is shown on the top line of the input
panel. Pressing Ctrl-R again while building it registers that part as well (there is no limit
on the depth). Enter stores the (reading, word) pair in the user dictionary and commits the
word to the application; the registered word becomes the first candidate the next time you
convert that reading. Cancelling with Esc (or Ctrl-G) returns to the state right before
Ctrl-R, and moving the focus away ends registration without committing anything. Ctrl-R does
nothing for a conversion with okurigana. While building the word to register, Ctrl-U, Ctrl-I
and Ctrl-K right after Ctrl-J work the same way (only in the innermost step when registrations
are nested), and the switched word goes in at the word's cursor with the next key. The label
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

While Sekka is active, a printable key typed with Alt held down is committed as the character
without Alt (it does not reach the editor's key bindings). If a preedit, a first candidate or
a reselection is still pending, the character is appended to it and committed together. Keys
that do not produce a character, such as Enter, Esc, BackSpace, Tab and the arrows, and Alt
combined with Ctrl or Super are forwarded to the application as before.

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

## Installation

Prebuilt binaries are provided for Linux on x86_64 only, through Nix (the flake) or as .deb and
.rpm packages on GitHub Releases. Both include the master dictionary (`master-dict.db`), so no
separate dictionary is needed. See "License" for the source and license of the dictionary.

### Nix and NixOS

`packages.x86_64-linux.default` of the flake in this repository provides the addon and the
dictionary (`lib/fcitx5/sekka.so`, the `sekka.conf` files under `share/fcitx5/`, and
`share/fcitx5/sekka/master-dict.db`). `packages.x86_64-linux.fcitx5-with-sekka` is fcitx5 with
Sekka built in (the same wrapper as NixOS's `i18n.inputMethod.fcitx5.addons`). There are no
outputs for systems other than x86_64-linux.

```sh
nix profile install github:YuSabo90002/fcitx5-sekka
```

On newer Nix, `nix profile add` can be used instead of `nix profile install`. To install fcitx5
from Nix together with Sekka instead of using your distribution's fcitx5, install
`github:YuSabo90002/fcitx5-sekka#fcitx5-with-sekka`. To only build it without installing (the
result appears in `./result`):

```sh
nix build github:YuSabo90002/fcitx5-sekka
```

On NixOS, add the flake to the inputs of your system flake and put the package in
`i18n.inputMethod.fcitx5.addons`:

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

After `nixos-rebuild switch`, log in again and add Sekka in the fcitx5 configuration. The
dictionary is found through `XDG_DATA_DIRS`, so the dictionary path setting is not needed (see
"Dictionary search").

### The Cachix binary cache

The CI of the public repositories pushes the build results of `master` and of `v*` tags to the
public Cachix cache `sekka` (<https://sekka.cachix.org>). With the cache, the Rust library
(libsekka) and the dictionary do not have to be built locally. With the Cachix CLI, run the
following (it adds the URL and the public key of the cache to your Nix configuration):

```sh
cachix use sekka
```

On NixOS, write it in the configuration instead. Copy the public key exactly as shown on the
<https://sekka.cachix.org> page.

```nix
nix.settings.substituters = [ "https://sekka.cachix.org" ];
nix.settings.trusted-public-keys = [ "<the public key shown on https://sekka.cachix.org>" ];
```

- Using the cache means installing build results signed with that public key as they are,
  without building them again locally. Add it only if you trust that key.
- Adding yourself to Nix's `trusted-users` or enabling `accept-flake-config` is not
  recommended. Adding a user to `trusted-users` effectively gives that user root, and
  `accept-flake-config` accepts flakes changing your Nix configuration without asking. This
  flake has no `nixConfig`, so neither is needed.
- The cache only works when the package is built with the nixpkgs pinned by this flake's
  `flake.lock`. If you replace Sekka's nixpkgs with your own, for example with
  `inputs.sekka.inputs.nixpkgs.follows`, the result differs from the CI build, the cache is
  not used, and the Rust library (libsekka) and the dictionary are built locally.

### Debian and Red Hat families (GitHub Releases)

When a `v*` tag is pushed to a public repository, its CI creates the GitHub Release of that
version and attaches the packages. Packages are provided only for the following releases,
whose fcitx5 is 5.1.13 or later.

| Distribution | libsekka ([Releases](https://github.com/YuSabo90002/libsekka/releases)) | fcitx5-sekka ([Releases](https://github.com/YuSabo90002/fcitx5-sekka/releases)) |
|---|---|---|
| Ubuntu 26.04 LTS | `libsekka_<libsekka-version>-1.ubuntu26.04_amd64.deb` | `fcitx5-sekka_<fcitx5-sekka-version>-1.ubuntu26.04_amd64.deb` |
| Fedora 44 | `libsekka-<libsekka-version>-1.fc44.x86_64.rpm` | `fcitx5-sekka-<fcitx5-sekka-version>-1.fc44.x86_64.rpm` |
| Fedora 45 | `libsekka-<libsekka-version>-1.fc45.x86_64.rpm` | `fcitx5-sekka-<fcitx5-sekka-version>-1.fc45.x86_64.rpm` |

The version numbers of libsekka and fcitx5-sekka are separate and do not always match. The
fcitx5-sekka package depends on the libsekka package of the version it requires, or a later
version within the same minor version (for example, fcitx5-sekka `0.13.0` requires libsekka
`0.13.0` or later and earlier than `0.14`). Download the package for your release from the
fcitx5-sekka Releases, check the libsekka version it requires in its dependencies, and then
download a libsekka package of a version in that range (usually the newest one in the range)
from the libsekka Releases.

```sh
dpkg-deb -f ./fcitx5-sekka_<fcitx5-sekka-version>-1.ubuntu26.04_amd64.deb Depends
rpm -qpR ./fcitx5-sekka-<fcitx5-sekka-version>-1.fc44.x86_64.rpm | grep libsekka
```

apt and dnf refuse to install a libsekka outside that range together with it. Each Release also has `SHA256SUMS`, the SHA256 of
every attached package in the `sha256sum` format. The packages are not signed and are not
served from a package repository, so check them before installing, in the directory you
downloaded them to (the `SHA256SUMS` of the two Releases have the same name, so download them to
separate directories, or check one before downloading the other):

```sh
sha256sum -c --ignore-missing SHA256SUMS
```

Then install the two together (on Fedora 45, read `fc44` as `fc45`):

```sh
sudo apt install ./libsekka_<libsekka-version>-1.ubuntu26.04_amd64.deb ./fcitx5-sekka_<fcitx5-sekka-version>-1.ubuntu26.04_amd64.deb
```

```sh
sudo dnf install ./libsekka-<libsekka-version>-1.fc44.x86_64.rpm ./fcitx5-sekka-<fcitx5-sekka-version>-1.fc44.x86_64.rpm
```

After installing, restart fcitx5 and add Sekka in the fcitx5 configuration. The dictionary is
installed at `/usr/share/fcitx5/sekka/master-dict.db`, and its source and license at
`/usr/share/doc/fcitx5-sekka/LICENSE.dictionary`. The packages are not served from a
repository, so new versions are not delivered automatically. To update, download the packages
from the new Release and install them the same way (check the libsekka version the new
fcitx5-sekka requires as well). When libsekka releases a newer version within the same minor
version (a patch version), you may replace libsekka alone.

### Releases without a package

No package is provided for these releases:

- Debian 13 (trixie) and Debian 12 (bookworm): their fcitx5 is older than 5.1.13.
- Ubuntu 24.04 LTS and Ubuntu 22.04 LTS: their fcitx5 is older than 5.1.13.
- RHEL 8, 9 and 10 (including EPEL): no fcitx5 packages are available.
- Any architecture other than x86_64.

On other distributions whose fcitx5 is 5.1.13 or later (for example Arch Linux, openSUSE
Tumbleweed or Debian testing), build from source as described in "Building" below.

## Dependencies

- fcitx5 5.1.13 or later (the dictionaries are located through the new `StandardPaths` API; `FCITX_ADDON_FACTORY_V2` also needs 5.1.12. The 5.1.2 of Ubuntu 24.04 is too old)
- libsekka (the `sekka` pkg-config module)
- CMake 3.13 or later and a C++20 compiler
- gettext
- GoogleTest (only with `-DENABLE_TEST=ON`)
- Notifications (optional): fcitx5's notifications addon, used to report a dictionary load
  failure

## Building

Install libsekka first, from the root of the libsekka repository (checkout):

```sh
cargo cinstall --release --prefix=/usr --libdir=lib
```

Then build the addon, from the root of the fcitx5-sekka repository (checkout):

```sh
cmake -S . -B build -DENABLE_TEST=ON
cmake --build build
(cd build && ctest)
sudo cmake --install build
```

## The master dictionary

No dictionary is generated by default. Only with an explicit `-DSEKKA_BUILD_DICT=ON` does the
build fetch SKK-JISYO.L (pinned to a fixed commit and verified by SHA256), generate
`master-dict.db` and install it into `${FCITX_INSTALL_PKGDATADIR}/sekka/` with mode 0444.

```sh
cmake -S . -B build -DSEKKA_BUILD_DICT=ON -DSEKKA_DICT_TOOL=/path/to/sekka-dict-tool
cmake --build build
```

In an offline environment, pass `-DSEKKA_SKKJISYO_SOURCE=<path to a fetched SKK-JISYO.L>`.

The output has to be mode 0444. The master dictionary is mmapped, so the addon refuses to
load it from a path writable by the running user (to avoid SIGBUS from a rewrite while
mapped).

## Dictionary search

When the "Dictionary path" setting is empty (the default), Sekka looks for
`sekka/master-dict.db` in the fcitx5 data directories in the following order and uses the
first one it can load.

1. `$XDG_DATA_HOME/fcitx5/` (`~/.local/share/fcitx5/` when `XDG_DATA_HOME` is not set)
2. `fcitx5/` under each directory listed in `$XDG_DATA_DIRS`, in order
3. fcitx5's own installed data directory (for example `/usr/share/fcitx5/`)

- To use your own dictionary, place it at `$XDG_DATA_HOME/fcitx5/sekka/master-dict.db`; it
  takes priority over the system one.
- The dictionary file must not be writable by the running user (mode 0444, as
  `sekka-dict-tool` produces it). A candidate that is writable, corrupt or unreadable is
  reported in a notification and skipped, and the next candidate is tried (see "The master
  dictionary" for why a writable dictionary is refused).
- When no dictionary is found anywhere, a notification lists the searched locations (the
  first three and the number of the rest). Input keeps working without a dictionary; text is
  committed as hiragana.
- A path entered in "Dictionary path" is used as it is, without searching. If that path
  cannot be loaded, Sekka does not fall back to a dictionary the search would find (so that a
  typo does not go unnoticed).
- If the 0.1.0 default `/usr/share/fcitx5/sekka/master-dict.db` is still in the configuration,
  it is treated the same as empty and the search is used. The configuration file is not
  rewritten.
- On systems without `/usr/share`, such as NixOS, no configuration is needed as long as the
  `share` directory of the prefix where fcitx5-sekka is installed is listed in
  `XDG_DATA_DIRS`.

## Configuration

Editable from fcitx5's configuration tool (`fcitx5-configtool`).

| Item | Default |
|---|---|
| Dictionary path | empty (searched automatically; see "Dictionary search") |
| User dictionary path | empty (`$XDG_DATA_HOME/fcitx5/sekka/user-dict.db`, or `~/.local/share/fcitx5/sekka/user-dict.db` when `XDG_DATA_HOME` is not set) |
| Conversion key | `Control+j` |
| SandS (`SandS`) | off |
| Sticky shift key (`StickyShiftKey`) | empty (sticky shift off) |
| Hint key (`HintKey`) | `semicolon` (`;`) |
| Candidate selection keys (`SelectionKeys`) | `asdfjkl` (the home row `a s d f j k l`, 7 per page). `1234567890` (the digits, 10 per page) can also be chosen |
| Candidate layout (`CandidateLayout`) | `Vertical`. `Horizontal` can also be chosen |

A change to the dictionary path takes effect without restarting fcitx5. Clearing it switches
back to the search. Changes to SandS, the sticky shift key and the hint key also take effect
at once, without a restart. Changes to the candidate selection keys and the candidate layout
take effect from the next candidate window, without a restart.

## License

GPL-3.0-or-later; see [LICENSE](LICENSE).

The master dictionary `master-dict.db` included in the packages (the Nix flake and the .deb and
.rpm packages on GitHub Releases) is generated from the dictionary data SKK-JISYO.L
(<https://github.com/skk-dev/dict>, at the commit pinned in `cmake/FetchSkkJisyo.cmake`). It is
a derived work of SKK-JISYO.L and is distributed under the same license, GPL-2.0-or-later. The
source and license of the dictionary are installed as `share/doc/fcitx5-sekka/DICTIONARY` in
the Nix package and as `/usr/share/doc/fcitx5-sekka/LICENSE.dictionary` by the .deb and .rpm
packages.
