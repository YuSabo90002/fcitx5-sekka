# Building fcitx5-sekka

[日本語版 / Japanese version](build.md)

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
