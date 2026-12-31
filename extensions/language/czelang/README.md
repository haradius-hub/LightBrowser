# Czech language resources

This directory contains the Czech (`cs-CZ`) language pack for LightBrowser.

## Package type

This is a passive localization resource pack, not a functional JavaScript extension. It must not contain or require an extension `manifest.json`, background/content scripts, host permissions, page access, or the JavaScript extension API.

The browser's localization subsystem loads it through the language settings. It is intentionally stored under `extensions/language/` to keep language resources separate from ordinary functional extensions such as AdBlock.

## Package files

- `metadata.json` — locale and package metadata only; no scripts or permissions.
- `lightbrowser_cs_CZ.ts` — editable Qt Linguist translation source (to be added when source UI strings are ready).
- `lightbrowser_cs_CZ.qm` — compiled Qt translation catalogue generated from the `.ts` file during build/release.

The metadata schema and loading/fallback rules are defined in [the localization design](../../../docs/LOCALIZATION.md). The compiled `.qm` file is a build artifact and is not committed at this stage.
