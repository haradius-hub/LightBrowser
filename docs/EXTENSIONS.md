# Add-on manifest, loading and security

LightBrowser separates add-ons into four categories. Every installable package has a common `manifest.json`, but each type has a different type-specific schema and a dedicated manager. A shared manifest does **not** mean shared execution privileges.

## Directory layout

```text
extensions/
├── language/
│   └── <locale>/
│       └── manifest.json
├── passive/
│   └── <package>/
│       └── manifest.json
├── active/
│   └── <extension>/
│       └── manifest.json
└── theme/
    └── <theme>/
        └── manifest.json
```

## Common manifest fields

Every package manifest uses these common fields:

| Field | Required | Meaning |
|---|---:|---|
| `name` | yes | Human-readable package name |
| `id` | yes | Stable unique identifier; lowercase ASCII letters, digits and hyphens |
| `version` | yes | Semantic version (SemVer) |
| `author` | yes | Author or maintainer attribution |
| `description` | yes | Short plain-text description |
| `type` | yes | Exactly one of `language`, `passive`, `theme`, `active` |

The manifest format itself is versioned with a required `manifest_version` integer. Package-specific resource paths are declared only by the relevant type. The proposed `main` field is **not universal**: language packs, themes and passive data packages do not have an executable entry point. Active extensions declare their entry points in their active-specific fields.

All paths are relative to the package root. The loader must reject absolute paths, parent traversal (`..`), symlink escapes, missing files, duplicate JSON keys, invalid UTF-8, unknown mandatory fields, unsupported manifest versions, and unreasonable file/package sizes. Resource paths must resolve inside the package root after canonicalization.

## Type-specific fields

### Language

- `strings`: required relative path to a translation resource file.
- No scripts, background process, content scripts, website permissions, or browser API access.

Example:

```json
{
  "manifest_version": 1,
  "name": "CZE-lang",
  "id": "czelang",
  "version": "1.0.0",
  "author": "LightBrowser contributors",
  "description": "Český překlad uživatelského rozhraní",
  "type": "language",
  "strings": "strings.json"
}
```

The existing Qt Linguist `.ts`/`.qm` design may be used as the actual catalogue format; the manifest's `strings` field must point to the chosen, documented resource format. Do not silently treat arbitrary JSON as a Qt translation catalogue. Locale identity should be declared in the language resource metadata or a documented locale field.

### Passive

- `resources`: required list of data files or resource directories.
- Data only; no executable code, hooks, scripts, or permissions.

Example:

```json
{
  "manifest_version": 1,
  "name": "Example filter data",
  "id": "example-filter-data",
  "version": "1.0.0",
  "author": "Example maintainers",
  "description": "Data-only filtering resources",
  "type": "passive",
  "resources": ["filters.txt"]
}
```

### Theme

- `colors`: required relative path to a palette definition.
- `icons`: optional relative path to a directory of theme icons.
- Optional declarative stylesheet/resource fields may be added by a later schema revision.
- No arbitrary scripts, website permissions, or access to extension APIs. Styles must be scoped to browser UI and validated.

Example:

```json
{
  "manifest_version": 1,
  "name": "Dark Minimal",
  "id": "dark-minimal",
  "version": "1.0.0",
  "author": "Example author",
  "description": "Tmavé minimalistické téma",
  "type": "theme",
  "colors": "colors.json",
  "icons": "icons/"
}
```

### Active

Active extensions may declare executable entry points and request narrowly scoped permissions. The exact API and supported permission set are versioned separately from the manifest format.

- `background`: optional event-driven background script.
- `content_scripts`: optional page scripts with explicit match patterns.
- `action`: optional toolbar action/popup.
- `permissions`: optional list of recognized permission identifiers.
- `config`: optional path to a declarative configuration schema/defaults file.

Example:

```json
{
  "manifest_version": 1,
  "name": "Light AdBlock",
  "id": "light-adblock",
  "version": "1.0.0",
  "author": "LightBrowser contributors",
  "description": "Základní blokování reklam a sledovacích skriptů",
  "type": "active",
  "background": "background.js",
  "permissions": ["network-filter"],
  "config": "adblock-config.json"
}
```

AdBlock filter lists remain data-only packages under `extensions/passive/adblock/`; the active component consumes validated rules through a narrow browser-core network-filter capability. Filter contents are never executed as code.

## ExtensionLoader and managers

The planned `ExtensionLoader` is a discovery and validation/dispatch component, not a universal code executor:

1. Discover package directories only in the four configured category roots.
2. Parse and validate `manifest.json` against the schema for its declared `type`.
3. Verify that the declared type matches the directory category. A mismatch is rejected, not silently moved or reinterpreted.
4. Validate IDs, versions, required fields, paths, package size, and referenced resources.
5. Dispatch to exactly one manager:
   - `LanguageManager`
   - `PassivePackageManager`
   - `ThemeManager`
   - `ActiveExtensionManager`
6. The active manager checks API version, engine capabilities, signatures/provenance where applicable, and user-approved permissions before enabling code.

Only `ActiveExtensionManager` may execute extension JavaScript. Language, passive, and theme packages are treated as data. The managers must not follow symlinks outside the package root.

Installation by copying a folder is a convenience, not a trust decision. Newly discovered active extensions remain disabled until the user reviews and approves their permissions. For downloaded packages, verify signed catalogue metadata and package hashes before installation. Provide clear errors and never silently grant new permissions after an update.

## Security model for active extensions

- Use least privilege and explain permissions in plain language.
- Content scripts run in an isolated world where supported; never expose privileged objects to page JavaScript by default.
- Keep extension storage separate from website storage and from other extensions.
- Do not allow arbitrary native C++ plugins as ordinary extensions.
- Do not allow extensions to disable TLS checks or alter browser security policy.
- Provide per-extension disable, remove, permission review, and diagnostic logging.
- A crash or failure in an extension must not take down the browser core.
- Unknown permissions are rejected; they are never treated as harmless or silently ignored.

## Engine neutrality

The extension host talks to the browser core, never directly to renderer-specific APIs. Each engine adapter advertises capabilities. Unsupported APIs fail explicitly and safely. Broad Chrome/Firefox WebExtensions compatibility is not a v1 promise.
