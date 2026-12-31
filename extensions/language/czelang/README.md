# Czech language resources

This directory is reserved for the Czech (`cs-CZ`) language pack: translated LightBrowser UI strings and locale metadata.

## Package type

This is a passive localization resource pack, not a functional JavaScript extension. It must not contain or require an extension `manifest.json`, background/content scripts, host permissions, page access, or the JavaScript extension API.

The browser's localization subsystem loads it through the language settings. It is intentionally stored under `extensions/language/` to keep language resources separate from ordinary functional extensions such as AdBlock.

Keep translated strings separate from source strings and follow the package format defined in [the localization design](../../../docs/LOCALIZATION.md). The concrete catalogue file format will be fixed before implementing its loader.
