# Localization and language packs

## Purpose and directory boundary

Language packs live under `extensions/language/` deliberately. They are distributed alongside extensions, but they are **not ordinary browser extensions** and must never be loaded by the JavaScript extension host.

The directory layout separates two different kinds of add-ons:

- `extensions/language/<locale>/` contains translations and locale resources for the LightBrowser interface.
- `extensions/<feature>/` contains functional extensions/modules, such as the optional ad blocker, which may request narrowly scoped browser capabilities.

A language pack must not need host permissions, page access, content scripts, background scripts, notifications, or the JavaScript extension API. It is data consumed by the browser's localization subsystem.

## Translation format

Use Qt's established translation tooling rather than inventing an executable extension format:

- `.ts` files are editable translation sources maintained by translators.
- `.qm` files are compiled translation catalogues loaded at runtime through Qt's `QTranslator`.
- `metadata.json` contains only package metadata (locale, display names, and package format version). It is not an extension manifest and must not contain scripts or permissions.

This keeps translation authoring compatible with Qt Linguist and avoids a custom parser or runtime. The localization subsystem should load only validated catalogue resources from this directory. The package discovery layer reads `metadata.json` for language packs (not the JavaScript-extension manifest) and accepts only a safe locale identifier and a real `.qm` file located directly inside the package directory.

A language package should follow this shape:

```text
extensions/language/czelang/
├── metadata.json
├── lightbrowser_cs_CZ.ts
└── lightbrowser_cs_CZ.qm
```

The `.ts` source belongs in the source repository; CMake compiles it to an embedded `.qm` resource during the build. The built-in Czech catalogue is loaded through `QTranslator`, and the Language menu switches between English and Czech immediately; the selected locale is persisted in `QSettings`. The package-folder installer remains available for separately distributed language packs, whose `.qm` files are validated as package data. Language packs can now be installed through the package-folder installer; imported packages are validated, staged, and left disabled by default. Once enabled in the extension manager, they appear in the Language menu and can be selected immediately. The selected package ID and locale are persisted; if the selected package is disabled or removed, the browser falls back to English.

## Metadata fields

The initial metadata format should contain:
- `format_version` — integer identifying the language-pack metadata schema;
- `locale` — locale identifier such as `cs-CZ`;
- `name` — language name in English;
- `native_name` — language name in its own language;
- `catalogue` — relative path to the compiled `.qm` file.

Metadata is descriptive only. Reject unsupported format versions, invalid locale identifiers, absolute paths, and paths that escape the package directory.

## Loading and fallback

- The browser selects a locale through its own settings, not through the extension manager.
- The current UI always offers English and the built-in Czech catalogue. Enabled third-party language packages are listed separately in the Language menu and loaded only after explicit user selection.
- The selected external package ID and locale are persisted. If a selected package is disabled or removed, the browser falls back to English.
- English is the default and safe fallback if a catalogue cannot be loaded.
- Missing translation keys fall back individually to the default catalogue.
- Invalid, incompatible, or incomplete packages are rejected or safely ignored with a diagnostic; they must not prevent the browser from starting.
- Language-pack updates must not execute code or change browser permissions.

## Czech package

The initial package is `extensions/language/czelang/` and targets `cs-CZ`. It is a resource pack, not a JavaScript extension. Keep translated strings separate from source strings so other locales can follow the same schema.
