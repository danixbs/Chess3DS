# Asset credits

| Files in this release | Origin and format | Conditions |
| --- | --- | --- |
| tools/draw-piece.cjs, tools/pieces.cjs, source/atlas.hpp, source/pieces.hpp | Chess3DS procedural drawings, converter and renderer. Six vector designs with individual light and dark accents. Chess3DS uses one transparent sheet of 64×64 sprites. No private sprite, platform graphic or external set is used as input to the generator | GPL-3.0-or-later for project contributions |
| source/ui/theme.hpp, source/art.hpp, source/ui/bots.hpp | Project palettes, flat board drawing and geometric avatars | GPL-3.0-or-later |
| assets/icons/*.svg, tools/icons.py, source/ui/icon_data.hpp | Project vectors and compiled atlas. An optional development preview uses a local font | GPL-3.0-or-later. No preview font is redistributed |
| tools/review-icons.ps1, source/ui/review_data.hpp | Project-drawn review marks in two sizes | GPL-3.0-or-later |
| tools/app-icon.ps1, assets/Chess3DS-24.png and -48.png, docs/rc1/banner.svg | Project rook, two launcher sizes and source banner | GPL-3.0-or-later. Platform names are descriptive |
| assets/sounds/*.wav, tools/sounds.py, source/sounds.hpp | Original Chess3DS mix and menu effects, 13 mono 16-bit clips at 22,050 Hz. The recorded project mix uses independently generated A/B effects and local edits. No soundtrack | Project grant GPL-3.0-or-later for rights held. The supplied WAVs are the editable input. The private comparison recordings are excluded |
| romfs/puzzles.bin, tools/import-puzzles.cjs and import_puzzles.cpp | [Lichess puzzle database](https://database.lichess.org/#puzzles). 100,000 selected records from a 6,217,718-row import, ratings 399–3180. Snapshot fingerprint 2997542134 | [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/). Importer under project license |
| source/opening_names.hpp, tools/openings.cjs | [Lichess opening names](https://github.com/lichess-org/chess-openings), generated from five TSV files | CC0 1.0 for data. Project license for converter |
| source/training_data.hpp, other lesson and bot definitions | Project training prompts, chess positions, move lists and native profiles | Project license for original expression. No claim over chess rules or move facts |
| docs/rc4/*.png, docs/rc5/*.png, docs/rc6/*.png | Paired framebuffers from Azahar QA runs of project UI. The rc.4 boards show the new two-tone artwork. Online game examples use test identities and simulated state. No login QR codes or real account screenshots | Project screenshots for documentation. Underlying third-party rights remain with their holders |
| Text rendering | citro2d uses the system font at runtime | No system font file, Nintendo keys or firmware distributed |

The working tree also contains historical artwork, sound experiments and reference material. Those items are outside the release. They are not sources of permission. The [software notices](THIRD_PARTY_NOTICES.md) cover the embedded open DSP replacement.

For an exact package, the puzzle bank SHA-256 is `f97cbc67dc1fe4afec91e2912ddaefa36bff9f0280906e7846d06efe78a1065d` (case insensitive). OpenDSP SHA-256 is `0039935e1f4dc4962d7331f557a88c110beea3144276de1a477d4dec71c7e500`.
