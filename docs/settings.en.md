# Configuring fcitx5-sekka

[日本語版 / Japanese version](settings.md)

## Configuration

Editable from fcitx5's configuration tool (`fcitx5-configtool`).

| Item | Default |
|---|---|
| Dictionary path | empty (searched automatically; see "Dictionary search" in [dictionary.en.md](dictionary.en.md#dictionary-search)) |
| User dictionary path | empty (`$XDG_DATA_HOME/fcitx5/sekka/user-dict.db`, or `~/.local/share/fcitx5/sekka/user-dict.db` when `XDG_DATA_HOME` is not set) |
| Conversion key | `Control+j` |
| SandS (`SandS`) | off |
| Sticky shift key (`StickyShiftKey`) | empty (sticky shift off) |
| Hint key (`HintKey`) | `semicolon` (`;`) |
| Candidate selection keys (`SelectionKeys`) | `asdfjkl` (the home row `a s d f j k l`, 7 per page). A string of 1 to 10 characters without repeats, each a lowercase letter, a digit or a symbol (not an uppercase letter or a space). The order is the order of the labels and the number of characters is the number of candidates on one page. For example `asdfjkl`, `1234567890`, `aoeuhtns`, `asdfjkl;`. An invalid value is replaced with `asdfjkl` and a notification tells you |
| Candidate layout (`CandidateLayout`) | `Vertical`. `Horizontal` can also be chosen |

A change to the dictionary path takes effect without restarting fcitx5. Clearing it switches
back to the search. Changes to SandS, the sticky shift key and the hint key also take effect
at once, without a restart. Changes to the candidate selection keys and the candidate layout
take effect from the next candidate window, without a restart.
