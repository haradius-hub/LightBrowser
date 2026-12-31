# Extensions: authoring and security

## Two separate add-on categories

LightBrowser keeps language resources in the same top-level add-on area for discoverability, but deliberately separates them from functional extensions:

- `extensions/language/<locale>/` — translation catalogues and locale metadata. These are passive resource packs loaded by the browser's localization subsystem. They are **not** JavaScript extensions, do not use the extension manifest, and receive no browser or website permissions.
- `extensions/<feature>/` — functional extensions/modules such as AdBlock. These may use the versioned extension API, but only with explicit, narrowly scoped permissions.

The extension manager must not scan `extensions/language/` as an ordinary extension directory. Language packs are selected and managed through the browser's language settings. See [LOCALIZATION.md](LOCALIZATION.md).

## Goal

Functional extensions should be straightforward for ordinary developers to write, inspect, package, and share. The same extension package should work with every LightBrowser engine that supports the APIs it requests.

## Initial authoring format

Use a small folder containing:
- `manifest.json` — name, version, entry points, minimum LightBrowser extension API version, and requested permissions;
- `background.js` — optional event-driven background logic;
- `content.js` — optional page-level script;
- `popup.html`, `popup.js`, and `popup.css` — optional toolbar popup;
- `icons/` — optional icons.

The initial API should be intentionally small and documented with copyable examples. Prefer familiar JavaScript and standard web technologies over requiring C++ or a custom build tool. A basic extension should be installable by copying its folder or opening a packaged archive, subject to the same validation and permission prompts as store-installed extensions.

Illustrative manifest (the exact schema is versioned and will be validated by the implementation):

```json
{
  "manifest_version": 1,
  "name": "Example helper",
  "version": "1.0.0",
  "description": "A small example extension",
  "permissions": ["activeTab", "storage"],
  "background": "background.js",
  "content_scripts": [
    {
      "matches": ["https://example.org/*"],
      "js": ["content.js"]
    }
  ],
  "action": {
    "popup": "popup.html"
  }
}
```

The public API should be asynchronous and promise-based where practical. It should provide only documented browser capabilities, such as:
- `browser.tabs` — query the active tab and request navigation;
- `browser.storage` — extension-owned local settings;
- `browser.notifications` — notifications after permission;
- `browser.runtime` — lifecycle and message passing;
- `browser.action` — toolbar popup and badge.

The names above describe the intended API shape, not an already implemented API. Version it, document every method, and provide a small starter template and examples before declaring extension support stable.

## Security model

- Functional extensions are disabled by default until the user installs/enables them.
- Show requested permissions in plain language before first use and whenever they expand.
- Use least privilege: no broad host access unless explicitly requested.
- Content scripts run in an isolated world where the engine supports it. Do not expose privileged browser objects to page JavaScript or inject extension code into the page's main world by default.
- Keep extension storage separate from website storage and from other extensions.
- Do not allow arbitrary native C++ plugins as ordinary extensions. Native modules would run with application-level privileges and are a separate, advanced, explicitly trusted integration mechanism if ever added.
- Validate manifests, paths, package sizes, signatures (for signed catalogue packages), and API versions. Prevent path traversal and executable payloads disguised as data.
- Extensions must not be able to disable TLS checks, alter browser security policy, or access passwords/cookies unless a narrowly scoped, explicit permission is designed and approved.
- Provide per-extension disable, remove, permission review, and diagnostic logging.
- A crash or failure in an extension must not take down the browser core.

## Engine neutrality

The extension host talks to the browser core, never to a renderer-specific API. Each engine adapter advertises capabilities. The extension manager checks requested permissions and required capabilities before enabling an extension. Unsupported APIs must fail explicitly and safely.

A later compatibility layer may implement a subset of WebExtensions, but broad Chrome/Firefox WebExtensions compatibility is not a v1 promise.
