# Privacy in Chess3DS 1.0.0-rc.6

This independent application runs on your console. There is no Chess3DS account service, advertising, app telemetry, third-party analytics SDK or automatic crash upload. Signing in is optional.

## What stays on the SD card

Chess3DS uses `sdmc:/3ds/Chess3DS-Lichess/`. An installation can detect the presence of the other edition's unfinished-game marker for fair play. It does not import the other edition's account or games.

| Purpose | Examples | Retention and deletion |
| --- | --- | --- |
| Resume play and preferences | Player name, stats, clocks, sound, orientation, theme | Local settings, profile and backups until reset or removed |
| Library | Game IDs, names, dates, move history, ratings, PGN, local review, exports, studies | Until you remove the games, files or directory. Exports and original PGNs are separate copies |
| Practice | Local puzzle results, streaks, rating, daily cache, training history | Kept for progress and offline play |
| Lichess | Optional encrypted credential, transfer file, game lock, player lists per account and pending rated puzzle ID | Local sign-out removes saved credentials and transfer files. Lists and library survive ordinary sign-out |
| Recovery | Temporary files and backups, active account identifier for a live game | Keep through reconnection. Finish games and reconcile pending results before removing data |

Other than the encrypted credential and transfer, treat SD data as readable. A person with access to the console or its backup may be able to use a remembered login. Use a private device and avoid shared emulator profiles. Import codes are sensitive. Protect and delete PC download copies separately.

## When the app goes online

* Local games, the bundled puzzle bank and local Stockfish analysis can run offline. Opening online sections, refreshing an official daily puzzle or restoring a remembered login can initiate requests. Some views periodically refresh while active. Public requests disclose your network address, request time, client identifier and requested resources.
* Lichess receives account requests, scope information and a bearer credential when required. Game actions send identifiers, moves, challenges, clock choices or decisions to its servers. Rated puzzles can send your result and affect your **Lichess puzzle rating**. Public lookups include usernames, game IDs, study references or tournament IDs. Online play can be visible to others. See [Lichess privacy](https://lichess.org/privacy) and [terms](https://lichess.org/terms-of-service).
* Optional analysis tools send the selected position or opening queries to lichess.org, explorer.lichess.org or tablebase.lichess.ovh. Treat a position as potentially identifiable. Avoid using remote tools for private positions. The local analyzer does not require these services.
* The optional HTTPS return page is operated by whoever hosts the configured address. Its server can receive your IP, authorization code and state in the URL. The supplied page generates a QR code locally, strips the query from browser history and clears the displayed QR after 90 seconds. Server logs can persist. Use a trusted operator with query logging disabled. There is no default hosted callback. The SD transfer tool uses browser cryptography locally. The camera decodes a QR frame on the console.
* Downloading from GitHub or filing an issue is separate from using the app. A public issue is public. Read [GitHub's privacy statement](https://docs.github.com/en/site-policy/privacy-policies/github-general-privacy-statement). Do not upload a screenshot of a login, a save directory or a private game.

## Your choices

Finish active games first. Open the Lichess account menu and choose **Sign out locally**, or **Clear local lists & sign out** to remove that account's favorites, recent opponents and challenge list too. A pending rated result is retained to avoid duplicate submissions. Revoke the grant or token in [Lichess preferences](https://lichess.org/account/oauth/token) from a trusted browser as well. If you lose the device, revoke immediately. Local deletion cannot retract a published game or change a provider's records. For a full local reset, quit, back up any library you intend to keep, and remove only the chosen edition's folder. Remove separate exports, backup copies and emulator duplicates independently.

## Service operators

This build runs directly against the indicated providers. No project-operated server or contact is asserted here. If a hosted callback, support channel, issue tracker or other processing is operated for users, its operator must assess responsibilities, document purposes and legal basis, recipients, transfers, retention and safeguards, and provide appropriate identity, rights and contact information before opening it. Controller status depends on actual processing. Where applicable, people may request access, correction, erasure, restriction or portability, object, withdraw consent and lodge a complaint with a supervisory authority such as the [Austrian Data Protection Authority](https://dsb.gv.at/). Direct provider-account requests to that provider. This notice does not establish a legal determination.
