# Localization and language packs

## Purpose and directory boundary

Language packs live under `extensions/language/` deliberately. They are distributed alongside extensions, but they are **not ordinary browser extensions** and must never be loaded by the JavaScript extension host.

The directory layout separates two different kinds of add-ons:

- `extensions/language/<locale>/` contains translations and locale resources for the LightBrowser interface.
- `extensions/<feature>/` contains functional extensions or modules, such as the optional ad blocker, which may request narrowly scoped browser capabilities.

A language pack must not need host permissions, page access, content scripts, background scripts, notifications, or the JavaScript extension API. It is data consumed by the browser's localization subsystem.

## Language-pack contents

A locale package should contain, at minimum:

- locale identifier using a documented format (for example `cs-CZ`);
- human-readable language name and native name;
- translation catalogue for UI message identifiers;
- optional locale metadata such as date, time, number, and text-direction conventions;
- package format/schema version.

The exact file format is an implementation decision to be fixed before the first loader is written. Do not invent a second executable extension manifest for language packs.

## Loading and fallback

- The browser selects a locale through its own settings, not through the extension manager.
- Prefer the user's explicit choice; otherwise use the operating-system locale when a matching translation exists, then fall back to English.
- Missing translation keys fall back individually to the default catalogue.
- Invalid, incompatible, or incomplete packages are rejected or safely ignored with a diagnostic; they must not prevent the browser from starting.
- Language-pack updates must not execute code or change browser permissions.

## Czech package

The initial package is `extensions/language/czelang/` and targets `cs-CZ`. It is a resource pack, not a JavaScript extension. Keep translated strings separate from source strings so other locales can follow the same schema.
