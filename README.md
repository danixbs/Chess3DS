![Chess3DS](docs/rc1/banner.svg)

# Chess3DS

**1.0.0-rc.6 · Independent Nintendo 3DS homebrew · Release candidate**

Play a local game, solve a puzzle or review a finished game on two native screens. Read the position on the upper display and move pieces on the lower touchscreen. Play offline without an account.

![Chess3DS pieces in Azahar, with the upper display on the left and the touch display on the right](docs/rc4/board.png)

[View the same position in Green](docs/rc4/green.png) · [See the promotion choices in a simulated game](docs/rc4/promotion.png)

The capture columns show the material difference for each side. At the end of a Lichess or pass-and-play game, the board stays visible for 1.5 seconds before the result menu opens. [Material in a simulated game](docs/rc5/material.png) · [Final position](docs/rc5/final.png)

## Download the Lichess edition

[Download the SD card ZIP](https://github.com/danixbs/Chess3DS/releases/download/v1.0.0-rc.6/Chess3DS-1.0.0-rc.6-SD.zip) · [Standalone 3DSX](https://github.com/danixbs/Chess3DS/releases/download/v1.0.0-rc.6/Chess3DS-1.0.0-rc.6.3dsx) · [All files, sources and checksums](https://github.com/danixbs/Chess3DS/releases/tag/v1.0.0-rc.6)

This is a **pre-release**. Back up your SD card before trying it. Start offline to explore the game without a login. You can switch between Classic and Green under **More → Settings → Appearance → Theme**.

## What you can do

* **Play** against eight local computer profiles with color choice, clocks and undo, or share the console in pass and play. Select a promotion by its piece. Black plays from the bottom in computer games.
* **Practice** with 100,000 bundled [Lichess puzzles](https://database.lichess.org/#puzzles), themes, difficulty, mistake review, a timed sprint and separate official and offline daily puzzles. Local progress stays separate from a Lichess rating.
* **Learn** with opening lessons, an analysis board, endgame positions and a bounded offline Stockfish 8 search. Move labels are estimates. Review a completed game without playing the next move.
* **Keep games** in a searchable local library. Resume local play, replay moves, import PGN or export a game.
* **Explore** public player histories, ratings, competitions, standings, completed games and Lichess TV. Public endpoints and availability may change.

The Lichess Board client implements challenges, matchmaking, server AI, clocks, manual premoves, reconnect and server-confirmed results. Rated puzzles, optional account permissions, authenticated opening queries and online play require further real-account testing. They are **not verified end to end on this candidate**.

## Install with Universal-Updater

1. Back up your SD card. In Universal-Updater, open **Settings → Select UniStore → +**. Choose the QR scanner and scan the code below.
2. Select **Chess3DS** in the store list, open the game and install **Chess3DS.3dsx**. Keep the console online until the download finishes.
3. Start **Chess3DS** through the Homebrew Launcher. Select **Connect to Lichess** for online play or **Start offline** to play locally.

![Scan in Universal-Updater to add the Chess3DS store](unistore/Chess3DS-QR.png)

[UniStore URL for manual entry](https://raw.githubusercontent.com/danixbs/Chess3DS/main/unistore/Chess3DS.unistore) · [Setup for online play](#connect-to-lichess)

This is the project's own UniStore. You can switch back to Universal-DB under **Select UniStore**. Both the QR and SD methods install the same Lichess release candidate. The store writes only `/3ds/Chess3DS-Lichess/Chess3DS-Lichess.3dsx` on your SD card, even if you have a custom 3DSX directory. If interrupted, repeat the download before launching.

## Install or update

1. Use a Nintendo 3DS system with the Homebrew Launcher already installed. Back up the SD card.
2. Extract the SD ZIP to the root of the card. If using the standalone download, save it as `/3ds/Chess3DS-Lichess/Chess3DS-Lichess.3dsx`. The puzzle bank and audio component are embedded.
3. Launch **Chess3DS**. Choose **Start offline** or connect to Lichess. Find the version in About.
4. To update an existing installation, replace only the executable. Keep the rest of the folder. Never share a saved account or move its vault to another console.

![First launch in Azahar](docs/rc6/welcome.png)

## Test scope

The production binary started in Azahar with an Old 3DS profile. Separate instrumented builds passed [270 board and interface checks](docs/qa/rc6/lichess.txt) and [33 audio checks](docs/qa/rc6/audio.txt). This includes simulated server messages and mixer measurements. The project owner reports that RC 6 runs on a physical 3DS. Installation through Universal-Updater, live account play, Wi-Fi latency and speaker output still need separate verification. Try a casual game before considering rated play.

![Simulated game showing a three-point material deficit](docs/rc6/black-material.png)

Screenshots show the two native screens in Azahar, side by side. The online examples use test identities. The earlier board and promotion captures are from RC 4 and the end position is from RC 5.

## Controls

| Input | Action |
| --- | --- |
| Lower touchscreen | Tap origin and destination, or drag where available. Tap cards and back buttons directly |
| D-pad and A | Move the cursor and confirm |
| B | Deselect, cancel or go back |
| L / R | Change hub tabs or navigate pages where shown |
| START | In-game options |
| X / Y | Context action shown on the current screen |

Only the lower display accepts touch. In Azahar, click the lower screen even if your display layout makes the upper board larger. For a local claimable draw, open the game menu and choose the claim. An announced move appears next to the claim when required.

## Connect to Lichess

1. Set the correct console date and connect to trusted Wi-Fi. Select **Play online** in Lichess mode. A console browser is unnecessary.
2. On a trusted device, use [Lichess personal tokens](https://lichess.org/account/oauth/token) with only `board:play` for board games. Enter the token **only** on your own console or use the [local encrypted transfer tool](tools/Lichess-Import.html) offline on a trusted PC. Never enter your password in Chess3DS. Store a token only on a private device.
3. For SD transfer, put `lichess.import` in the matching edition folder. Select **SD import** and enter the 32 digits from the PC. Remove the PC copy. Optional rated puzzle access needs the separate puzzle scopes described in the app.
4. The default QR links to token creation. Two-way OAuth needs a trusted, separately hosted HTTPS callback. No callback service is supplied. See [build and setup](BUILD.md).
5. Finish live games before switching modes. For local sign-out use **More on Lichess → Manage account**. Revoke remote permissions in your Lichess preferences as well.

## FAQ and limitations

**Why is analysis blocked?** During your own game or an unresolved game check, assistance is locked. Reconnect with the same account, finish any game in the original edition and verify its status. Follow [Lichess fair play](https://lichess.org/page/fair-play).

**Does offline training change my online rating?** No. An explicitly rated Lichess puzzle is a separate operation. Never use an engine during a live game.

**Why does an online feature fail?** Check time, connectivity, token scope and provider availability. Respect rate-limit messages. The server decides clocks and results. An emulator cannot establish physical Wi-Fi latency or battery life.

**Can I build it?** See [BUILD.md](BUILD.md). With the listed toolchain installed, run `./build.ps1 -Edition Lichess`. See the [privacy notice](PRIVACY.md), [security guidance](SECURITY.md) and [contribution guide](CONTRIBUTING.md).

## Credits and independence

Chess3DS is an independent, unofficial homebrew project. It is not affiliated with or endorsed by Nintendo or Lichess. Names describe compatibility and data sources only.

The project is distributed under [GPL-3.0-or-later](LICENSE), with [third-party notices](THIRD_PARTY_NOTICES.md) and [asset credits](ASSET_CREDITS.md). Thanks to the Stockfish authors, Lichess contributors, devkitPro community, OpenDSP, Nayuki and quirc authors.

**AI disclosure.** Development used extensive AI assistance across source code, interface and sound design, tooling, documentation and tests. The project still requires human review, real account verification and further physical console testing.
