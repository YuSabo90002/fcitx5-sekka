{
  description = "fcitx5-sekka — Fcitx5 input method addon for the Sekka modeless Japanese input model";

  inputs = {
    # The tag must equal "v" + the GITHUB_ACTION_BUILD_SEKKA_VERSION line of
    # CMakeLists.txt; bin/check_libsekka_tag.sh checks this in CI.
    libsekka.url = "github:YuSabo90002/libsekka/v0.11.0";
    # Build against the same nixpkgs as libsekka (same glibc, libstdc++ and
    # fcitx5), so the libsekka store path matches the one its own flake builds.
    nixpkgs.follows = "libsekka/nixpkgs";
  };

  outputs = { self, nixpkgs, libsekka }:
    let
      system = "x86_64-linux";
      pkgs = import nixpkgs { inherit system; };
      lib = pkgs.lib;

      libsekkaPkg = libsekka.packages.${system}.default;

      # Read the version from project(fcitx5-sekka VERSION ...) in
      # CMakeLists.txt instead of writing it a second time here.
      cmakeLines = lib.splitString "\n" (builtins.readFile ./CMakeLists.txt);
      versionMatches = lib.filter (m: m != null)
        (map (builtins.match "project\\(fcitx5-sekka VERSION ([0-9.]+).*") cmakeLines);
      version = builtins.head (builtins.head versionMatches);

      # SKK-JISYO.L from skk-dev/dict. The commit and SHA256 are the same values
      # as SEKKA_SKKJISYO_COMMIT and SEKKA_SKKJISYO_SHA256 in
      # cmake/FetchSkkJisyo.cmake; the sandbox has no network, so the file is a
      # fixed-output fetch and CMake's file(DOWNLOAD) is skipped.
      skkJisyoCommit = "14a1df7ec8f84410f5fb006978cf00878768150a";
      skkJisyoL = pkgs.fetchurl {
        name = "SKK-JISYO.L";
        url = "https://raw.githubusercontent.com/skk-dev/dict/${skkJisyoCommit}/SKK-JISYO.L";
        sha256 = "c791f578d1b4040fce282db29bc22b2cc7ea46f83e269fab2e0fa779e2967e40";
      };

      dictionaryNotice = pkgs.writeText "DICTIONARY" ''
        Master dictionary of fcitx5-sekka
        =================================

        share/fcitx5/sekka/master-dict.db is generated at build time from
        SKK-JISYO.L of the SKK dictionary project:

          Source:  https://github.com/skk-dev/dict
          File:    SKK-JISYO.L
          Commit:  ${skkJisyoCommit}
          URL:     ${skkJisyoL.url}

        SKK-JISYO.L is distributed under the GNU General Public License,
        version 2 or (at your option) any later version (GPL-2.0-or-later).
        The generated master-dict.db is a work derived from it and is
        distributed under the same terms. The full source of the dictionary is
        available at the commit above.

        fcitx5-sekka itself is licensed under GPL-3.0-or-later.
      '';

      fcitx5-sekka = pkgs.stdenv.mkDerivation {
        pname = "fcitx5-sekka";
        inherit version;

        src = lib.cleanSource ./.;

        nativeBuildInputs = [
          pkgs.cmake
          pkgs.kdePackages.extra-cmake-modules
          pkgs.gettext
          pkgs.pkg-config
        ];

        buildInputs = [
          pkgs.fcitx5
          libsekkaPkg
        ];

        cmakeFlags = [
          (lib.cmakeBool "SEKKA_BUILD_DICT" true)
          "-DSEKKA_SKKJISYO_SOURCE=${skkJisyoL}"
          "-DSEKKA_DICT_TOOL=${libsekkaPkg}/bin/sekka-dict-tool"
        ];

        postInstall = ''
          install -Dm444 ${dictionaryNotice} $out/share/doc/fcitx5-sekka/DICTIONARY
        '';

        meta = {
          description = "Fcitx5 addon for Sekka, a modeless romaji-to-kana-kanji input method (with the SKK-JISYO.L master dictionary)";
          longDescription = ''
            fcitx5-sekka is a Fcitx5 input method addon built on libsekka.
            The package includes a master dictionary generated from SKK-JISYO.L
            of https://github.com/skk-dev/dict (commit ${skkJisyoCommit}),
            which is licensed under GPL-2.0-or-later; see
            share/doc/fcitx5-sekka/DICTIONARY. The addon itself is licensed
            under GPL-3.0-or-later.
          '';
          homepage = "https://github.com/YuSabo90002/fcitx5-sekka";
          license = [
            lib.licenses.gpl3Plus
            lib.licenses.gpl2Plus
          ];
          platforms = [ system ];
        };
      };
    in
    {
      packages.${system} = {
        inherit fcitx5-sekka;
        default = fcitx5-sekka;
        # The same fcitx5 wrapper the NixOS module builds from
        # i18n.inputMethod.fcitx5.addons.
        fcitx5-with-sekka = pkgs.qt6Packages.fcitx5-with-addons.override {
          addons = [ fcitx5-sekka ];
        };
      };
    };
}
