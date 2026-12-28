# Third-party notices and source obligations

Chess3DS 1.0.0-rc.6, Lichess Edition. Original project code and project-owned material are available under the GNU General Public License, version 3 or any later version, without warranty. See [LICENSE](LICENSE). Upstream terms, author credits and exceptions remain in force for their respective files.

## Software incorporated in the executable

| Component and authors | Source or version | Redistribution terms and included notice |
| --- | --- | --- |
| [Stockfish](https://github.com/official-stockfish/Stockfish/tree/sf_8), Tord Romstad, Marco Costalba, Joona Kiiski, Gary Linscott and contributors | sf_8, modified ARM11 subset in source/vendor/stockfish, [AUTHORS](source/vendor/stockfish/AUTHORS) | GPL-3.0-or-later. Retain the notices, license and changes, and provide corresponding source for the combined work. [GPL](docs/licenses/Stockfish.txt) |
| [QR Code generator](https://github.com/nayuki/QR-Code-generator), Project Nayuki | C snapshot in source/vendor/qrcodegen.* and JS in tools/lichess-callback/qrcodegen.js | MIT. Keep [copyright and permission](docs/licenses/Nayuki.txt) |
| [quirc](https://github.com/dlbeer/quirc), Daniel Beer and contributors | source/vendor/quirc snapshot | ISC. Keep [copyright and permission](docs/licenses/quirc.txt) |
| [OpenDSP](https://github.com/Cellenseres/OpenDSP), Cellenseres | v1.3.1, assets/opendsp/opendsp.cdc, linked via source/opendsp.S | BSD-2-Clause. Include the [license and disclaimer](assets/opendsp/LICENSE) with binaries |
| [libctru](https://github.com/devkitPro/libctru), [citro2d](https://github.com/devkitPro/citro2d), [citro3d](https://github.com/devkitPro/citro3d), devkitPro contributors including smealum and fincs | 2.7.1, 1.7.0, 1.7.1 | zlib-style terms. Preserve [notices](docs/licenses/3ds-libraries.txt) and do not misrepresent the origin |
| [curl](https://curl.se/), Daniel Stenberg and contributors | libcurl 8.4.0, devkitPro port | [curl license](docs/licenses/curl.txt), retain notice |
| [Mbed TLS](https://github.com/Mbed-TLS/mbedtls), Arm and contributors | 2.28.8, devkitPro port | Apache-2.0 option of [upstream terms](docs/licenses/mbedtls.txt). Retain [license](docs/licenses/Apache-2.0.txt) and applicable notices |
| [Jansson](https://github.com/akheron/jansson), Petri Lehtinen and contributors | 2.13 | MIT. Retain [notice](docs/licenses/jansson.txt) |
| [zlib](https://zlib.net/), Jean-loup Gailly and Mark Adler | 1.3.1 | [zlib terms](docs/licenses/zlib.txt). Preserve attribution |
| [GCC runtime](https://gcc.gnu.org/) and [Newlib](https://sourceware.org/newlib/) contributors | GCC 16.1.0, newlib 4.6.0.20260123 | [GCC Runtime Library Exception](docs/licenses/GCC-Runtime.txt) and [component-specific Newlib notices](docs/licenses/Newlib.txt). See also the GPL text. Toolchain itself is not shipped |
| Public trust anchors, Mozilla CA collection via MSYS2 | source/roots.hpp, seven PEM certificates | [MPL 2.0](docs/licenses/Mozilla-2.0.txt) notice for the [CA collection](https://curl.se/docs/caextract.html). The selected subset and source form are included. No private keys |

The reproducible snapshot for files without a recorded upstream revision is identified by the per-file SHA-256 manifest. The program uses the devkitPro toolchain and portlibs as external build requirements, not official Nintendo SDK files. Diagnostic directory prefixes in the final linked image have been normalized. No TLS algorithm or certificate check was modified by that packaging step.

## Distribution procedure

Keep the complete source ZIP, license and all notices available alongside each binary at equivalent access and no extra charge. Include all changes, generator inputs, data, build and installation scripts. Do not rely on a moving branch or links to an unmodified engine. The original Stockfish source header dates and notices are retained. The Chess3DS port introduced in 0.12.0 replaces the desktop worker and command entry with a bounded single-worker driver and a small hash table. See adapter.inc, thread.h, search.cpp and the per-file change comments. This distribution includes the actual compiled port. The release includes a separate Dependencies ZIP with additional upstream sources, devkitPro port recipes, patches and checksums.

## Data and services

See [asset credits](ASSET_CREDITS.md). The [Lichess server](https://github.com/lichess-org/lila) has its own AGPL terms. The application connects to documented services. It does not redistribute the server implementation. [Lichess API terms](https://lichess.org/terms-of-service) govern service use separately. No proprietary logos, downloaded game archives or player credentials are bundled.
