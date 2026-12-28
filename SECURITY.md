# Security and fair play

This is a release candidate. Keep online play to controlled tests until release gates have been reviewed. Do not send secrets to a maintainer. Never enter a password in Chess3DS. Use a personal token with the smallest required scope and disable remembering on shared devices.

## Reporting a concern

Use the repository's private vulnerability reporting channel if enabled. If unavailable, request a private contact without posting technical details, proof data or a live game. Provide the edition, version and a minimal synthetic example. For a suspected leak, revoke the token immediately, sign out, invalidate transfer files and review backups. Deleting a Git file alone does not remove history.

## Implementation boundary

* HTTPS is restricted to fixed service origins, with CA verification and hostname checks and without following redirects. OAuth uses a public client, S256 PKCE, random state, a five-minute deadline and single-use return data. The optional callback has no embedded secret. Only configure a trusted HTTPS operator. Local sign-out does not revoke a remote token.
* The vault and optional import use authenticated encryption through mbedTLS. A per-console key is used for remembered credentials. Emulator identity can be copied. Physical compromise, malicious system software, a replaced SD configuration and a hostile callback are outside that protection. Never share an emulator profile.
* Local player lists use validated identifiers. External game data is untrusted. Size, recursion and move validation reduce risk. They cannot prove that all files or servers are safe.
* `lichess::Session::restricted()` controls input, background engine work and online analysis. An in-progress game, unresolved status, matchmaking or a detected sibling lock blocks assistance. Finish the game and verify the account through the original edition. Do not delete a lock to continue playing. The app cannot detect play on an unrelated device when signed out.
* Only user-chosen moves and manually entered premoves are permitted in live games. The board stream decides results. Never consult another analysis tool during your own game. See [Lichess fair play](https://lichess.org/page/fair-play), [Board API](https://lichess.org/api) and [API usage](https://lichess.org/page/api-tips).
* Recheck bundled library versions, trust anchors, provider changes and package hashes before publishing. The installed portlibs are not a guarantee of current security support. Authenticated network tests and a hardware pass are outstanding.
