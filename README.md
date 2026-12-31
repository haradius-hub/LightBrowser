# LightBrowser

A lightweight, modular, cross-platform desktop web browser for Linux and Windows.

## Project direction

LightBrowser is being developed in C++17 with Qt 6 and CMake. Version 1 starts with Qt WebEngine, but the browser core is designed around engine-neutral interfaces. The long-term v3 goal is to let users choose among Qt WebEngine, WebKit, and Gecko wherever a maintained, secure adapter is genuinely supported on their operating system.

The primary Linux targets are **Debian, Linux Mint, and Linux Mint Debian Edition (LMDE)**. Windows is also a supported development target. Engine availability may differ by platform; see [the rendering architecture](docs/ARCHITECTURE.md).

## Lightweight-first design

LightBrowser aims to use fewer resources than Falkon in comparable everyday scenarios. This is a measurable engineering target, not a claim that the current prototype is already lighter.

The project will prioritize:
- no background services or helper daemons unless genuinely necessary;
- a minimal UI and a small default feature set;
- no bundled third-party extensions by default;
- controlled cache and background activity;
- explicit, testable tab suspension rather than silently discarding pages;
- measuring aggregate browser-process memory (PSS where available), startup time, and idle CPU use against Falkon on the same machine.

Qt WebEngine is Chromium-based, as is Falkon's rendering foundation, so the application cannot assume that a smaller UI automatically means lower memory use. Process and memory measurements will guide design decisions.

## Rendering engine roadmap

- **Version 1:** Qt WebEngine, core browser UI, tabs, navigation, settings, Czech localization, and a clearly scoped basic ad blocker. Establish engine-neutral interfaces and capability reporting from the beginning.
- **Version 2:** bring in a maintainable WebKit adapter where platform support and integration quality justify it; improve extension security and tab/session management.
- **Version 3:** evaluate and, if a maintainable desktop integration is proven, add Gecko. Deliver an engine manager that lets users install and select supported engines from inside the browser.

The v3 goal is engine choice, not a promise that every engine will run on every OS. In particular, Gecko desktop embedding and cross-platform WebKit support require feasibility work. Do not display an engine as installable until its adapter, package, updates, security, and platform compatibility are verified.

## Add-ons and languages

Functional extensions use a small manifest and ordinary JavaScript, without requiring C++ or engine-specific APIs. They use a versioned, permission-aware browser API.

Language packs are intentionally kept separately under `extensions/language/czelang/` (locale `cs-CZ`). They are passive translation/locale resources, not JavaScript extensions, are not scanned by the extension manager, and receive no website or browser permissions. They are selected through the browser's language settings.

See [docs/EXTENSIONS.md](docs/EXTENSIONS.md) and [docs/LOCALIZATION.md](docs/LOCALIZATION.md).

## Build prerequisites

- CMake 3.21 or newer
- C++17 compiler
- Qt 6 with Widgets and WebEngineWidgets

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

## Current development status

- **Project version:** `0.1.0` (from `project(LightBrowser VERSION 0.1.0)` in `CMakeLists.txt`).
- **Stage:** early Qt WebEngine prototype; this is not a stable release.
- **Implemented foundation:** C++17/Qt 6/CMake structure, abstract web-view interface, render factory, initial tabbed Qt WebEngine window, and navigation controls.
- **CI:** GitHub Actions build matrix for Debian Trixie, Linux Mint 22.3, LMDE 7, and Windows; an SPDX/GPL source check is also part of CI. A green result must be confirmed for the exact commit before calling that revision verified.
- **Not yet implemented:** Czech runtime localization, persistent settings, a functional extension API/manager, ad blocking, robust session restore, and the engine manager.
- **Release restriction:** no binary redistribution until the exact third-party licensing audit and all source/notice obligations are complete.

See [docs/ROADMAP.md](docs/ROADMAP.md) for milestones and their current completion state. Roadmap entries do not imply implementation or test completion.

## Licensing

Original LightBrowser code is intended for GPL-3.0-or-later. Qt and third-party components retain their own licenses. See [docs/LICENSING.md](docs/LICENSING.md) and [docs/THIRD_PARTY_NOTICES.md](docs/THIRD_PARTY_NOTICES.md). Binary redistribution is blocked until the exact Qt/engine/dependency audit and all corresponding-source and notice obligations are complete.
