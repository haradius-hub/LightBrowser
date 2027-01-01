# LightBrowser project structure

This document describes the intended source layout and distinguishes implemented foundations from planned subsystems. A directory name in this document is not a claim that its implementation already exists.

## Repository layout

```text
LightBrowser/
├── .github/
│   └── workflows/
│       └── build.yml
├── docs/
│   ├── ARCHITECTURE.md
│   ├── CHANGELOG.md
│   ├── EXTENSIONS.md
│   ├── LICENSING.md
│   ├── LOCALIZATION.md
│   ├── PASSWORD_MANAGER.md
│   ├── PERFORMANCE.md
│   ├── PROJECT_STRUCTURE.md
│   ├── ROADMAP.md
│   └── THIRD_PARTY_NOTICES.md
├── extensions/
│   ├── language/
│   │   └── czelang/
│   │       ├── manifest.json
│   │       └── README.md
│   ├── passive/
│   │   └── adblock/
│   ├── active/
│   │   ├── adblock/
│   │   └── password-manager/
│   │       └── README.md
│   └── theme/
├── scripts/
│   └── check_spdx.py
├── src/
│   ├── core/
│   │   ├── AbstractWebView.h
│   │   ├── ExtensionManifestValidator.h
│   │   ├── ExtensionManifestValidator.cpp
│   │   ├── RenderFactory.h
│   │   └── RenderFactory.cpp
│   ├── render/
│   │   ├── qtwebengine/
│   │   ├── webkit/
│   │   └── gecko/
│   ├── ui/
│   │   ├── MainWindow.h
│   │   └── MainWindow.cpp
│   └── main.cpp
├── tests/
│   └── ExtensionManifestValidatorTest.cpp
├── CMakeLists.txt
├── LICENSE
└── README.md
```

Some future directories above are architectural destinations and may currently contain only a README or may not yet exist. Check the repository tree before treating them as implemented modules.

## Source responsibilities

- `src/core/`: engine-independent browser interfaces, package validation, extension host and shared services.
- `src/render/qtwebengine/`: first rendering backend (Qt WebEngine).
- `src/render/webkit/` and `src/render/gecko/`: research/adapter destinations; not currently supported rendering engines.
- `src/ui/`: browser window, tabs, navigation and settings UI.
- `tests/`: automated unit and integration tests.
- `scripts/`: repository checks and release-support tooling.
- `docs/`: architecture, roadmap, licensing, security and contributor guidance.

## Add-on package categories

The four package roots are intentionally separate:

| Directory | Purpose | Executes JavaScript? |
|---|---|---:|
| `extensions/language/<locale>/` | UI translations | No |
| `extensions/passive/<package>/` | Filter lists, dictionaries and other data | No |
| `extensions/active/<extension>/` | Functional browser extensions | Yes, after permission approval |
| `extensions/theme/<theme>/` | Declarative browser appearance | No |

Each package has a `manifest.json` with common identity fields and type-specific fields. The manifest type must match its parent category. Only the active-extension manager may execute extension JavaScript. Language packs and themes do not receive website permissions.

### Planned active extension API

Active extensions will use a versioned, engine-neutral browser API, initially designed around:

- `browser.tabs` — tab information and user-authorized tab actions.
- `browser.storage` — isolated per-extension storage.
- `browser.notifications` — browser-mediated notifications.
- `browser.runtime` — lifecycle, messaging and API version information.
- `browser.action` — toolbar/action UI.

The API will expose only capabilities supported by the selected rendering backend. Unsupported capabilities must fail clearly; extensions must not reach into QtWebEngine, WebKit or Gecko APIs directly.

## Planned security boundaries

- Validate manifests and all referenced paths before a package is loaded.
- Reject path traversal, symlink escapes, malformed identities and unsupported permissions.
- Keep passive resources data-only; never interpret filter lists as executable code.
- Keep content scripts isolated from page JavaScript and privileged browser objects.
- Require explicit permission review before enabling a new active extension.
- Keep password-vault operations behind a trusted browser-core credential broker, not unrestricted extension storage or page access.
- Verify package hashes and signatures before installing downloaded packages.
- Do not support arbitrary native C++ extension modules.

## Implementation status

Implemented foundations:
- C++17, Qt 6 and CMake project.
- Initial Qt WebEngine browser window and rendering abstraction.
- CI workflow and SPDX/GPL check.
- Typed add-on manifest design and initial C++ manifest validator.
- Initial Qt Test/CTest tests for valid and invalid package cases.

Not yet complete:
- Full ExtensionLoader and category-specific managers.
- Strict duplicate-key/UTF-8 manifest handling and complete permission registry.
- JavaScript extension runtime and public API.
- Language catalogue build/install pipeline, theme manager and AdBlock integration.
- Password manager and secure credential broker.
- Production-ready package catalogue, signatures, installer and rollback.
- Verified builds and tests on every supported CI platform.

See [ROADMAP.md](ROADMAP.md) for milestones and [EXTENSIONS.md](EXTENSIONS.md) for the manifest and security contract.
