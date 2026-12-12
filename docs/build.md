# fcitx5-sekka のビルド

[English version](build.en.md)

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
