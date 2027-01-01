# Rendering architecture

## Product requirement

The final LightBrowser v3 goal is to let the user choose a rendering engine:
- Qt WebEngine (Chromium-based)
- WebKit
- Gecko (Firefox engine)

This choice must not require a different browser UI or a different functional extension package. It is a product goal and an architectural constraint from the beginning, not a promise that every engine will be available on every operating system. Each engine must pass a platform, security-update, licensing, and maintenance review before being offered as installable.

## Separation of responsibilities

The application is split into three layers:

1. **Browser core and UI** — tabs, address bar, navigation commands, downloads, permissions, profiles, settings, session restore, localization, and functional extension management. This layer must not include engine-specific headers or call engine APIs directly.
2. **Stable browser-facing interfaces** — interfaces for a web view, engine provider, profile/session data, permissions, downloads, and functional extension host capabilities. Engine-specific features are exposed through capability checks; the common UI must never assume that every engine supports every feature.
3. **Engine adapters** — one adapter per engine. An adapter translates the common interfaces into the engine's native API and reports its engine name, version, supported features, platform constraints, and security/update status.

The existing `AbstractWebView` and `RenderFactory` are an initial seam, not yet the complete v3 contract. Extend them deliberately before adding engine-specific functionality to the UI. Keep engine-specific source and dependencies in separate directories and CMake targets.

Localization is a separate browser-core subsystem. Language packs live under `extensions/language/<locale>/` for packaging/discovery purposes, but are passive data resources: they are not loaded by the JavaScript extension host and do not receive extension permissions. Functional extensions live in the other feature directories under `extensions/`. See [LOCALIZATION.md](LOCALIZATION.md) and [EXTENSIONS.md](EXTENSIONS.md).

## Engine availability and installation

The engine manager will show an **Engines** page in Settings with:
- installed engine, version, update status, and supported capabilities;
- available engines for this OS and application build;
- an explicit **Download / Install** action for each compatible engine;
- verification result and clear failure reason;
- a way to choose the default engine and, where supported, open a tab with another installed engine.

The manager must use a maintained project-controlled catalogue/manifest. It must not download arbitrary libraries from search results or unverified mirrors. If the user selects an engine that is not installed, LightBrowser should be able to automatically fetch the matching package after the user has chosen that engine (or enabled the corresponding automatic-download preference). It must not download every available engine by default. Before a large download, show its size, disk-space requirement, source, licence summary, and platform compatibility; allow cancellation. A separate opt-in setting may permit compatible security updates to download in the background, but installation/restart and switching the active engine must remain visible and controllable by the user. Every package entry must include OS/architecture, engine and adapter versions, minimum LightBrowser API version, dependencies, licence notices, file size, cryptographic hash, and a verifiable signature. Verify the signature and hash before installation; reject incompatible, unsigned, tampered, expired, or unsupported packages. Extract safely (no path traversal or overwrite outside the engine directory), install atomically, and retain a rollback path. Never silently replace the currently active engine. Ask before downloading large packages and explain disk-space requirements.

Prefer a distribution's maintained system package when that is the safest supported route. Where a self-contained runtime is needed, package it with the correct notices and update mechanism. Qt WebEngine deployment includes its runtime/process resources, not just one shared library.

The default engine must remain usable if an optional engine download fails or is removed. When the user requests an unavailable engine, the browser may download and install it automatically under the policy above, but must not silently switch existing tabs or change the default engine until the user confirms the switch. An engine update must not silently change profiles, cookies, passwords, or browsing data. Engine-specific profile data may not be portable; explain this before switching and keep profiles isolated unless a deliberate migration is implemented.

## Feasibility constraints to validate

- **Qt WebEngine:** the initial v1 backend and the baseline implementation. It is Chromium-based and has a multi-process architecture. Deployment requires its supporting libraries, plugins, resources, and WebEngine process files. Do not treat it as a tiny standalone DLL.
- **WebKit:** WebKitGTK is a maintained and credible Linux integration path, but it is GTK-oriented rather than a native Qt widget. A clean integration with the Qt UI needs a tested adapter/embedding strategy. Do not claim identical support on Windows merely because WebKit exists on Linux. Investigate platform-specific WebKit ports separately.
- **Gecko:** Mozilla's GeckoView is an embedding component for Android. It is not a ready-made Qt desktop widget for Debian, Mint, LMDE, or Windows. A desktop Gecko option may require controlling a separate Firefox/Gecko process and embedding or otherwise presenting its surface, which introduces substantial integration, accessibility, input, windowing, and lifecycle complexity. Treat desktop Gecko as a research item until a maintainable, supported approach is demonstrated.

Therefore, the v3 goal is **engine choice where a supported adapter is available**. Do not fake support with a menu entry or ship an unsafe/unmaintained engine simply to tick a box. Publish the exact platform/engine support matrix.

## Compatibility contract

The common API should cover at least:
- create/destroy view; load URL; back/forward/reload; current URL/title/loading state;
- navigation requests, new-window requests, and download requests;
- permission requests and decisions (camera, microphone, location, notifications, clipboard, etc.);
- cookie/profile separation and private sessions;
- zoom, find-in-page, printing, and history where supported;
- certificate and TLS error reporting without bypassing validation;
- capability discovery and engine/version diagnostics.

Engine-specific functionality must be exposed as optional capabilities with graceful UI fallbacks. Never weaken TLS validation, same-origin rules, sandboxing, or process isolation to make adapters look equivalent.

## Extension compatibility

Functional extensions must use the browser's own versioned, engine-neutral API. They must not call QtWebEngine, WebKit, or Gecko APIs directly. The extension host translates supported operations to each engine adapter. An extension that needs an unsupported capability is disabled for that engine with a clear explanation, rather than silently behaving differently.

See [EXTENSIONS.md](EXTENSIONS.md) for the authoring and security model.
