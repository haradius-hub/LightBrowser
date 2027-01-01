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
action opens this location. Use the Extension manager's **Install package...** action to select a package
folder. The installer validates either the common manifest.json format or the passive language-pack metadata.json format, copies the package to a staging
directory, rejects symlinks and unsupported entries, enforces size/count/depth
limits, re-validates the copied package, and atomically places it in the correct
category. Newly installed packages remain disabled. The manager can also uninstall a selected package after it has been disabled; it clears the saved activation preference and checks the package path before removing its files. Language packs can now be imported through the same folder installer using their passive `metadata.json` schema. The selected catalogue is validated and its package is installed disabled by default. Built-in English/Czech switching is available from the browser's **Language** menu and takes effect immediately; the selection is saved in `QSettings`. Separately installed third-party language packs are not yet exposed in that selector. Manual copying into other matching categories is also possible, followed by a browser restart.

There is not yet an online catalogue, signature verification, or automatic
update mechanism. Do not treat copying a package as a security
approval; active packages remain non-executable in this version.
