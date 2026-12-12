# fcitx5-sekka のインストール

[English version](install.en.md)

## インストール

ビルド済みのものは Linux の x86_64 向けだけで、Nix（flake）か、GitHub Release の .deb・.rpm で
入れる。どちらもマスター辞書（`master-dict.db`）を含むので、辞書を別に用意しなくてよい。
辞書の出典とライセンスは [README](../README.md#ライセンス) の「ライセンス」の節を参照。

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
`XDG_DATA_DIRS` から見つかるので、辞書パスの設定は要らない（[dictionary.md](dictionary.md#辞書の探索) の「辞書の探索」を参照）。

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
では、[build.md](build.md#ビルド) の「ビルド」の節のとおりソースからビルドする。
