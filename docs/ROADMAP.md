# Roadmap

## Version 1 — Qt WebEngine and architecture foundation

- [x] Establish C++17 / Qt 6 / CMake project structure.
- [x] Introduce an initial abstract rendering-view interface and factory.
- [x] Add an initial tabbed Qt WebEngine window.
- [x] Document the engine-neutral architecture and the long-term engine-selection goal.
- [x] Define four separate add-on categories: language, passive, active, and theme.
- [x] Define the common typed `manifest.json` format for passive-data, active-extension, and theme packages; language packs use their separate passive `metadata.json` schema.
- [x] Add Czech language-pack metadata and document the Qt `.ts` / `.qm` catalogue format.
- [x] Document ExtensionLoader validation/dispatch responsibilities and package security boundaries.
- [x] Define the separation between passive language packs, data-only packages, active JavaScript extensions, and declarative themes.
- [x] Add GitHub Actions CI for Debian, Linux Mint, LMDE, and Windows build targets.
- [x] Add an automated SPDX/GPL source-header check to CI.
- [x] Define GPL-3.0-or-later project licensing policy and add the complete GPL-3.0 text.
- [x] Define third-party license inventory and binary-release compliance gate.
- [x] Verify CI builds and unit tests on Debian Trixie, Linux Mint 22.3, LMDE 7, and Windows on the current source revision.
- [ ] Deliver a first hands-on preview in the 0.2.x development series: Qt WebEngine, address bar, navigation, basic tabs, and reproducible packages for supported test platforms.
- [x] Complete and verify the current automated unit-test suite on all configured CI platforms (manifest validation, package managers, and extension-service persistence).
- [x] Implement the initial ExtensionLoader and strict base manifest validation, including duplicate-key and UTF-8 checks; broader schema coverage and installation trust checks remain.
- [x] Implement separate LanguageManager, PassivePackageManager, ThemeManager, and ActiveExtensionManager dispatch (initial in-memory package registry).
- [ ] Expand the rendering contract with engine identity, capabilities, permissions, downloads, profiles, and lifecycle handling.
- [ ] Implement robust tab lifecycle and session handling.
- [x] Add QSettings persistence at the package-manager layer.
- [x] Wire persisted package state into application startup and the initial visible add-on manager UI; activation changes are saved immediately.
- [x] Discover and validate passive language-pack metadata, locale identifiers, and in-package `.qm` catalogue paths.
- [x] Generate the Czech (`cs-CZ`) `.qm` catalogue from Qt Linguist `.ts` source and embed it in the application resources.
- [x] Implement runtime English/Czech translation switching through `QTranslator`, with the selection persisted in `QSettings`.
- [ ] Implement passive package validation and data loading under `extensions/passive/`.
- [x] Integrate the bounded data-only ad-block filter parser with validated, enabled passive packages and the Qt WebEngine request interceptor.
- [x] Add a persistent user-visible Privacy → Block ads switch. The built-in browser capability does not execute extension JavaScript; filter data is loaded only from enabled passive packages.
- [ ] Implement the first versioned JavaScript extension API and minimal functional extension manager; it must scan only `extensions/active/`.
- [x] Add type-aware package activation state: multiple active extensions, one selected theme, one selected language, all disabled on discovery.
- [x] Persist activation choices through QSettings.
- [x] Expose per-package activation switches in the add-on manager UI, including exclusive language/theme selection.
- [x] Add an initial local package-folder installer for common-manifest packages with bounded staging, re-validation, and atomic placement.
- [x] Extend the package-folder installer to import language packs using their separate `metadata.json` schema, with staged re-validation and disabled-by-default installation.
- [x] Add safe local package removal for disabled packages, including path containment checks and activation-state cleanup.
- [ ] Add signed package catalogue, online discovery, verified updates, and rollback.
- [x] Apply built-in English/Czech language changes to the running browser UI without restart.
- [x] Expose enabled third-party language packs in the language selector, load only their validated `.qm` catalogues on explicit selection, and persist the selected package.
- [ ] Apply selected theme changes to the running browser UI.
- [ ] Design and implement the optional Light AI assistant as a separately switchable active extension with explicit page-context consent and local/remote provider support.
- [ ] Define and implement the declarative theme format and theme manager under `extensions/theme/`.
- [ ] Establish repeatable memory, startup-time, and idle-CPU benchmarks against Falkon.
- [ ] Evaluate memory use and safe tab-suspension behavior.
- [ ] Complete version-specific Qt/Qt WebEngine and transitive dependency audit for each OS/package.
- [ ] Generate and publish release SBOMs, source materials, and all required notices.
- [ ] Implement About → Legal Notices screen and package the license bundle.

## Version 2 — WebKit and advanced browser features

- [ ] Evaluate a maintainable WebKit backend for supported platforms; document exact OS coverage.
- [ ] Implement the WebKit adapter without leaking engine-specific APIs into the browser UI or extension API.
- [ ] Implement permission-aware extensions and a usable extension manager.
- [ ] Add session restore, tab groups, pinning, duplication, and reopen-closed-tab.
- [ ] Design and implement Light Password only after threat modelling and cryptographic review; support local-only vault operation first.
- [ ] Add optional Vaultwarden/Bitwarden-compatible synchronization only after protocol, authentication, encryption, and conflict-resolution interoperability tests.

## Version 3 — Gecko and user-selectable engines

- [ ] Prove a maintainable Gecko desktop integration; GeckoView alone is not a desktop Qt widget.
- [ ] Implement a Gecko adapter only after the feasibility, security, update, and platform review passes.
- [ ] Add an in-app engine manager with explicit Download / Install actions and user-configurable automatic download for a selected compatible engine.
- [ ] Add signed engine catalogue metadata, package hash/signature verification, safe installation, rollback, and update checks.
- [ ] Allow users to select the default engine and use other installed engines where supported.
- [ ] Publish the exact engine/platform support matrix and engine-specific limitations.
- [ ] Expand themes, RSS/reader features, and profile management.

Later ideas include device synchronization and broader WebExtensions compatibility. They are not commitments for the first release.

## Release rule

An engine is not considered supported because a menu item or factory enum exists. It must build, run, pass the browser's common conformance and security tests, have a maintained update path, and be documented for each supported OS. Do not merge an unverified engine into a stable release.

A binary release is blocked until the exact third-party inventory, source materials, license notices, and platform-specific obligations have been reviewed and completed.
