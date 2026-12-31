# LightBrowser add-on resources

This directory contains two deliberately separate categories:

- `language/` — passive language packs, selected through LightBrowser language settings. They are not functional extensions and receive no browser permissions.
- Other feature directories (for example `adblock/`) — functional extensions/modules that may use the versioned, permission-aware LightBrowser extension API.

The JavaScript extension manager must not treat `language/` as an extension search path.

See [the extension authoring and security model](../docs/EXTENSIONS.md) and [localization design](../docs/LOCALIZATION.md). These packages are resources/modules, not native C++ plugins.
