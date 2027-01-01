# Changelog

Notable user-facing changes are recorded here. Entries describe committed changes, not planned work.

## Unreleased

- Corrected language-pack discovery to use the documented passive `metadata.json` format instead of requiring a JavaScript-extension manifest; locale and catalogue paths are validated and covered by tests.

- Added safe package removal from the extension manager; enabled packages must be disabled first and their saved activation state is cleared.
- Added uninstall lifecycle tests, including persisted-state cleanup and rejection of package-directory symlink substitution.

- Added a local package-folder installer with staging, re-validation, atomic placement, symlink rejection, and import limits.
- Added tests for successful installation, disabled-by-default state, and duplicate package rejection.

- Reject symbolic-link package roots and test the manifest size limit.

- Hardened add-on manifest validation with strict UTF-8 checks, duplicate-key rejection, and safer resource-path validation.
- Added non-executing discovery and dedicated managers for language, passive-data, active-extension, and theme packages.
- Added per-user extension discovery and persistent activation settings; active-extension activation still cannot execute JavaScript.
- Added the first Extensions menu and category-aware manager dialog, including an action to open the per-user package directory.

- Documented the engine-neutral rendering architecture and long-term engine-selection goal.
- Defined the initial lightweight JavaScript extension model and security boundaries.
- Added planned directory slots for WebKit and Gecko adapters.
- Reserved extension resource/module locations for Czech language resources and ad blocking.

## Unreleased

- Added shared validation for passive language-pack metadata so discovery and installation enforce the same locale and `.qm` catalogue rules.
- Extended the local package-folder installer to accept language packs using `metadata.json`, stage and re-validate their contents, preserve the package directory ID, and install them disabled by default.
- Added regression coverage for language-pack installation, catalogue placement, duplicate rejection, and disabled state persistence.
- Added Qt Linguist build integration and the initial Czech `cs-CZ` translation catalogue.
- Added a Language menu with immediate English/Czech switching through `QTranslator`; the selected language persists in `QSettings` and falls back to English if the embedded Czech catalogue is unavailable.

- Added runtime selection of enabled third-party language packs; catalogues are loaded through owned `QTranslator` instances and the selected package is persisted. Disabling/removing the selected pack falls back to English.

- Added a data-only AdBlock parser for a deliberately limited hosts-file subset and exact-domain `||domain^` rules. It rejects unsupported syntax and unsafe destinations, enforces input bounds, and supports subdomain matching.
- Integrated the parser with Qt WebEngine's default-profile request interceptor and a persistent Privacy → Block ads switch. Only explicitly enabled passive packages with an `adblock` / `adblock-*` ID are considered; their manifests are revalidated before `.txt` resources are loaded.
- Added atomic multi-list replacement and read/write locking for safe access between the UI and WebEngine request threads. Tests cover explicit enablement, multiple lists, and preservation of the previous active rules after a failed reload.
- Added Czech translations and documented that the first implementation is not yet compatible with the full EasyList/Adblock Plus syntax.
