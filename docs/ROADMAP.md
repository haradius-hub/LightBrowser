# Roadmap

## Version 1 — Qt WebEngine

- [x] Establish C++17 / Qt 6 / CMake project structure.
- [x] Introduce an abstract rendering-view interface and factory.
- [x] Add an initial tabbed Qt WebEngine window.
- [ ] Verify clean builds on Linux and Windows.
- [ ] Add automated tests and CI.
- [ ] Implement robust tab lifecycle and session handling.
- [ ] Add persistent settings via QSettings.
- [ ] Add Czech localization.
- [ ] Design and implement a properly scoped basic ad blocker.
- [ ] Design extension loading and security boundaries.
- [ ] Evaluate memory use and safe tab-suspension behavior.
- [ ] Complete licensing and third-party notices.

## Version 2 — WebKit and advanced browser features

- [ ] Evaluate a maintainable WebKit backend for supported platforms.
- [ ] Implement a permission-aware extension interface.
- [ ] Add session restore, tab groups, pinning, duplication, and reopen-closed-tab.

## Version 3 — Gecko and user experience

- [ ] Evaluate a supported Gecko embedding approach.
- [ ] Add themes, RSS/reader features, and profile management.

Later ideas include device synchronization and broader WebExtensions compatibility. They are not commitments for the first release.
