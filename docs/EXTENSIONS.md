# Add-on manifest, loading and security

LightBrowser separates add-ons into four categories. Every installable package has a common `manifest.json`, but each type has a different type-specific schema and a dedicated manager. A shared manifest does **not** mean shared execution privileges.

## Directory layout

```text
extensions/
├── language/<locale>/manifest.json
├── passive/<package>/manifest.json
├── active/<extension>/manifest.json
└── theme/<theme>/manifest.json
```

## Common manifest fields

Every package manifest requires:

| Field | Meaning |
|---|---|
| `manifest_version` | Integer version of the manifest schema |
| `name` | Human-readable package name |
| `id` | Stable unique ID: lowercase ASCII letters, digits and hyphens |
| `version` | Semantic version (SemVer) |
| `author` | Author or maintainer attribution |
| `description` | Short plain-text description |
| `type` | Exactly `language`, `passive`, `theme`, or `active` |

The proposed `main` field is not universal: passive packages, language packs and themes have no executable entry point. Active extensions declare their entry points in active-specific fields. All resource paths are relative to the package root.

## Type-specific fields and examples

### Language

Required: `strings`, a relative path to the translation resource file. No scripts, background process, content scripts, website permissions, or browser API access.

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

The existing Qt Linguist `.ts`/`.qm` design may be used as the actual catalogue format; the `strings` field must point to the documented format. Do not silently treat arbitrary JSON as a Qt translation catalogue. Locale identity must be declared in a documented field or resource metadata.

### Passive

Required: `resources`, a list of data files/directories. Data only; no executable code, hooks, scripts, or permissions.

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

Required: `colors`, a relative path to a palette definition. Optional: `icons`, a relative path to an icon directory. Future schema revisions may add declarative stylesheet/resource fields. No arbitrary scripts, website permissions, or extension API access. Styles are scoped to browser UI.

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

Active extensions may declare executable entry points and request narrowly scoped permissions. The exact API and permission set are versioned separately.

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

`ExtensionLoader` is the discovery and validation component, not a universal code executor. Its implementation scans the four category roots, validates packages, reports invalid packages without aborting the whole scan, rejects duplicate package IDs and returns package metadata. `ExtensionManagerRegistry` then dispatches validated metadata to four separate managers (`LanguageManager`, `PassivePackageManager`, `ThemeManager`, `ActiveExtensionManager`). The managers keep category-specific package collections and reject packages of the wrong type or duplicate IDs.

1. Discover package directories only in the four configured category roots.
2. Parse and validate `manifest.json` against the schema for its declared `type`.
3. Verify that the declared type matches its directory category. A mismatch is rejected, not silently moved or reinterpreted.
4. Validate IDs, versions, required fields, paths, package size and referenced resources.
5. Dispatch to exactly one manager: `LanguageManager`, `PassivePackageManager`, `ThemeManager`, or `ActiveExtensionManager`.
6. Only the active manager may execute extension JavaScript. It checks API version, engine capabilities, package provenance/signatures and user-approved permissions before enabling code.

The C++ validator rejects absolute paths, parent traversal (`..`), symlink escapes, missing resources, unsupported manifest versions, invalid IDs/versions and manifests larger than 64 KiB. It returns the parsed `QJsonObject` from the same byte buffer it validated; the loader no longer reopens `manifest.json` between validation and metadata extraction, avoiding a validation/use race on that file. Canonicalized resource paths must remain inside the package root. A separate bounded structural scan rejects duplicate keys in every JSON object, including nested objects and keys that become identical after JSON escape decoding (for example, `name` and `na\\u006de`). Strict UTF-8 validation runs before JSON parsing. The scanner is deliberately limited to key uniqueness; Qt remains responsible for full JSON syntax validation.

The first local installer imports a selected package directory through the extension manager. It validates the source manifest, copies into a temporary directory under the target category, rejects symbolic links and unsupported filesystem entries, applies a 100 MiB and 10,000-entry limit (with a 32-level nesting limit), re-validates the copied package, then atomically renames it into place. Newly installed packages remain disabled. This local folder import is not a trust decision or a signature check. The manager also provides an uninstall action: packages must be disabled first, their resolved directory must be the expected direct child of the category directory, and the saved activation preference is cleared before the package tree is removed. Newly discovered active extensions remain disabled until the user reviews and approves permissions. Unknown permissions are rejected, never silently ignored. The initial validator currently recognizes only `network-filter`; the permission registry must be expanded deliberately alongside the public extension API. Downloaded packages require signed catalogue metadata and verified hashes before installation. Updates must not silently grant new permissions.

## Package activation and selection

The package list exposes an explicit enabled/disabled switch for every package. Discovery and installation never enable a package automatically.

- **Active extensions:** independent switches; any number may be enabled. Enabling one records the user's activation request, but does not execute JavaScript. Runtime execution remains blocked until permissions are reviewed/approved and a sandboxed host is available.
- **Themes:** exclusive selection; enabling a theme automatically disables the previously selected theme. Disabling the selected theme returns the browser to its default appearance.
- **Languages:** exclusive selection; enabling a language pack automatically disables the previous one. Disabling it returns to the application default language.
- **Passive packages:** data-only packages. Their enabled state controls whether a consumer may use their data; they never execute code.

The manager layer implements these state rules and can persist/restore user selections through `QSettings`. `ExtensionManagerService` now owns the application-level lifecycle: it creates the per-user extension directory when absent, discovers and validates packages at startup, dispatches them to the category managers, restores selections from the application settings file, and persists subsequent changes. The current application uses Qt's `AppDataLocation/extensions` for packages and `AppConfigLocation/settings.ini` for selections. Restoring a saved active-extension preference still does not execute JavaScript: permission approval and a sandboxed runtime remain separate prerequisites. A first visible extension manager dialog is now available from the browser's Extensions menu. It lists packages by category, persists checkbox changes, provides a shortcut to open the per-user extensions directory, imports local package folders, and removes disabled packages; language/theme selections remain exclusive. If saving an activation change fails, the service restores the previous in-memory selection. Applying language/theme changes at runtime is still a follow-up task. State changes are type-aware and do not imply that a package has passed trust or permission checks.

## Planned AI assistant extension

An optional **Light AI** assistant is planned as an active extension, not a mandatory browser-core feature. It will use the same versioned, engine-neutral extension API as other active extensions and will be independently switchable.

Security and privacy requirements:

- No page content, browsing history, passwords, form values, or cookies are sent to an AI provider by default.
- Reading the current page or selected text requires an explicit user action and a clear per-request preview/confirmation.
- Provider access is opt-in. Local/on-device providers should be supported where practical; remote providers require an explicitly configured endpoint and credentials stored in the operating system's secure credential store, never in the extension manifest or plain-text settings.
- The extension receives only narrow capabilities it needs. It cannot bypass origin isolation, TLS validation, permission prompts, or browser security controls.
- AI output is untrusted content: it cannot directly execute scripts, submit forms, install packages, or change browser settings without a separate user-confirmed action.
- Disabling the extension stops its activity and prevents further requests; it does not uninstall the package or erase user configuration unless the user asks.

The AI extension is a roadmap item, not an implemented feature or a promise that a particular provider/model is already supported.

## Active extension security

- Use least privilege and explain permissions in plain language.
- Content scripts run in an isolated world where supported; never expose privileged objects to page JavaScript by default.
- Keep extension storage separate from website storage and from other extensions.
- Do not allow arbitrary native C++ plugins as ordinary extensions.
- Do not allow extensions to disable TLS checks or alter browser security policy.
- Provide per-extension disable, remove, permission review and diagnostic logging.
- A crash or failure in an extension must not take down the browser core.

## Engine neutrality

The extension host talks to the browser core, never directly to renderer-specific APIs. Each engine adapter advertises capabilities. Unsupported APIs fail explicitly and safely. Broad Chrome/Firefox WebExtensions compatibility is not a v1 promise.

## Current implementation status

`ExtensionManifestValidator`, the non-executing `ExtensionLoader`, the four category-specific package managers, and `ExtensionManagerService` are implemented in `src/core/`. The service is connected to application startup and uses per-user data/configuration paths. Active extensions remain non-executable even when the user has enabled their package switch. The visible manager UI is implemented as an initial category-aware dialog with local folder import. The installer uses staging, validation and atomic placement, but signature verification, online catalogue, package updates, permission approval, sandboxed execution and runtime lifecycle management are not implemented. This is still an initial package-management layer, not a production-ready trust boundary.

## AdBlock network integration

For the Qt WebEngine backend, actual request blocking belongs in the browser's network-request path, using Qt WebEngine's `QWebEngineUrlRequestInterceptor` attached to the appropriate `QWebEngineProfile`. This allows a request to be blocked before it is sent, rather than relying only on cosmetic page modifications after content has loaded.

The planned design separates:

- Passive filter data: parsed as bounded, validated rules; never executed as code.
- Core filtering service: owns rule evaluation, allow/exception precedence, first-party context and update state.
- Qt WebEngine adapter: translates request metadata into the common filtering request and applies block/allow decisions through the engine API.
- Active AdBlock extension: provides user-facing controls and settings, but does not directly control the network stack.

Profile scope matters: an interceptor must be registered against the intended profile, not accidentally installed globally on a shared default profile. Per-profile rules, private/incognito behavior, exception handling and safe filter-list updates must be tested. The WebKit and Gecko adapters will need equivalent engine-specific network interception capabilities; the extension API must not expose those native APIs directly.
