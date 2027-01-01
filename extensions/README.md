# LightBrowser add-on resources

LightBrowser uses four separate add-on categories:

- `language/<locale>/` — passive translation resources loaded by the localization subsystem. No website permissions or executable extension code.
- `passive/<package>/` — data-only resources such as filter lists, dictionaries, and domain lists. Contents are validated and never executed.
- `active/<extension>/` — functional JavaScript extensions using the versioned, permission-aware LightBrowser API.
- `theme/<theme>/` — declarative appearance packages containing metadata, palettes, stylesheets, and assets. No arbitrary scripts or website permissions.

The ordinary JavaScript extension manager scans only `active/`. It must not scan or execute packages from `language/`, `passive/`, or `theme/`.

Ad blocking is split by responsibility: active integration belongs in `active/adblock/`; filter data belongs in `passive/adblock/`. The active module consumes validated data and connects to a narrow browser-core filtering capability.

See [the extension authoring and security model](../docs/EXTENSIONS.md) and [localization design](../docs/LOCALIZATION.md). Add-on packages are resources/modules, not native C++ plugins.
