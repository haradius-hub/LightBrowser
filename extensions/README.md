# LightBrowser add-on resources

LightBrowser uses four separate add-on categories:

- `language/<locale>/` — passive translation resources loaded by the localization subsystem. No website permissions or executable extension code.
- `passive/<package>/` — data-only resources such as filter lists, dictionaries, and domain lists. Contents are validated and never executed.
- `active/<extension>/` — functional JavaScript extensions using the versioned, permission-aware LightBrowser API.
- `theme/<theme>/` — declarative appearance packages containing metadata, palettes, stylesheets, and assets. No arbitrary scripts or website permissions.

`ExtensionLoader` discovers and validates packages in all four categories and dispatches them to separate category managers. Only the active-extension subsystem may ever receive executable JavaScript; language, passive-data, and theme packages remain non-executable. At the current development stage no extension JavaScript is executed at all.

Ad blocking is split by responsibility: active integration belongs in `active/adblock/`; filter data belongs in `passive/adblock/`. The active module consumes validated data and connects to a narrow browser-core filtering capability.

See [the extension authoring and security model](../docs/EXTENSIONS.md) and [localization design](../docs/LOCALIZATION.md). Add-on packages are resources/modules, not native C++ plugins.

## Per-user package directory

The application currently discovers installed packages below Qt's per-user
`QStandardPaths::AppDataLocation/extensions/` directory, using the same four
category folders shown above. The Extension manager's **Open extensions folder**
action opens this location. Copy a complete package folder (including its
`manifest.json` and referenced resources) into the matching category directory,
then restart the browser to rediscover it.

There is not yet a graphical installer, online catalogue, signature verification,
or automatic update mechanism. Do not treat copying a package as a security
approval; active packages remain non-executable in this version.
