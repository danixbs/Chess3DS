# Build and test Chess3DS

The reference build uses Windows PowerShell, Node 26.15.1 and devkitPro's 3DS packages. The devkitPro distribution is rolling. The installed package versions identify this toolchain more precisely than an installer number.

| Components | Versions observed |
| --- | --- |
| devkitARM / GCC / binutils | r68-1 / 16.1.0-1 / 2.46.0-1 |
| Rules, CRT, newlib | 1.6.0-4 / 1.2.6-1 / 4.6.0.20260123-5 |
| libctru, citro2d, citro3d | 2.7.1-1 / 1.7.0-1 / 1.7.1-2 |
| 3ds-curl, 3ds-mbedtls | 8.4.0-1 / 2.28.8-1 |
| 3ds-jansson, 3ds-zlib | 2.13-1 / 1.3.1-1 |
| 3dstools, tex3ds | 1.3.1 / 2.3.0-4 |

Install [devkitPro](https://devkitpro.org/wiki/Getting_Started), the 3ds-dev group and the four 3ds portlibs above. Set DEVKITPRO to the installation directory. The scripts also recognize the standard Windows installation. Install Node 24 or later. A native C++17 compiler is needed for host tests and puzzle regeneration only.

## Build from a fresh source extraction

Run from the directory containing build.ps1. The release includes a Dependencies ZIP with additional library sources and port recipes. Use the devkitPro packages below for a standard installation.

```powershell
./build.ps1 -Edition Lichess
Get-FileHash builds/*.3dsx -Algorithm SHA256
```

The Lichess build produces `builds/Chess3DS-1.0.0-rc.6.3dsx`. The release check validates both SMDH title fields for all 16 language slots. Compare with the published candidate checksums if available. Use a new directory when changing toolchains. The alternative Makefile is unverified. The scripts make no network requests during production compilation.

* `source/edition.hpp` holds product identity, version and stable SD paths. This snapshot targets Lichess only. Do not change data paths when changing visible branding. Update launcher and artwork references together.
* `source/main.cpp` links the app and UI headers. Lichess networking, account and service code lives in `source/lichess/`. Native bots and linked Stockfish are separate. See `source/engine/`, `source/vendor/` and `source/analysis.hpp`.
* Native data, embedded artwork and sounds are checked in. The release tree supplies `romfs/puzzles.bin`. The development fallback is `build/tactics/romfs/puzzles.bin`. No additional files belong in RomFS. Replacing the bank changes the reproducible input and may invalidate puzzle progress.
* `tools/normalize-diagnostics.cjs` replaces fixed-length SDK source directory prefixes in read-only diagnostic strings only. `tools/check-release.cjs` checks edition markers, the 3DSX header and common secret or test signatures. See SOURCE-SHA256SUMS.txt for exact input files in the staged source. A signature check is not a security guarantee.

## Optional piece conversion

The application embeds the checked-in `source/atlas.hpp`. Only run these commands to regenerate it from the project drawing code in `tools/draw-piece.cjs`. The two Node packages run on the build computer only. The first command requires network access. The second uses tex3ds from devkitPro.

```powershell
npm.cmd install --prefix ./build/atlas-tools --no-save --ignore-scripts --no-audit --no-fund @resvg/resvg-js@2.6.2 pngjs@7.0.0
node tools/pieces.cjs
```

The generated SVGs, PNG and texture are written to `build/pieces/`. Rebuild the application after conversion. The binary check verifies that the embedded texture matches the header.

## Test builds

Use a separate test SD or emulator profile. Run `./build.ps1 -Capture` to produce `build/board/rc-li.3dsx` or `./build.ps1 -AudioTest` for `build/audio-test.3dsx`. The board test uses simulated credentials for account actions. Never use real credentials with an instrumented build. Read the results in /3ds/Chess3DS/qa-rc6-li/ or /3ds/Chess3DS/audio-090.txt. Keep test builds separate from the application.

## Optional data and authentication work

* `node tools/import-puzzles.cjs --count 100000 --output romfs/puzzles.bin` uses Node Zstandard support, a host compiler and a Lichess export. Run in a scratch copy. Pass --input for an existing download. The current public database changes. Use the supplied bank to reproduce this build.
* `node tools/openings.cjs <chess-openings-directory>` processes a.tsv through e.tsv. `python tools/sounds.py --check` compares the supplied WAVs and header. Synthesis creates a different sound set. The optional artwork tools use System.Drawing, tex3ds and Pillow. No asset generation is required to build.
* For advanced OAuth only, serve the contents of tools/lichess-callback on a trusted HTTPS origin. Apply the supplied security headers, disable logging of queries and remove analytics. Review local privacy obligations first. Put only the exact HTTPS callback URL in callback.txt in the selected SD folder. The client uses chess3ds-board, S256 PKCE, a state value and a camera return QR. Verify redirect acceptance and any required client registration with [Lichess](https://lichess.org/api). This RC includes no hosted return service or application secret. Personal token entry remains available.
