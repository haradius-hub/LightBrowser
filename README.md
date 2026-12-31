# LightBrowser

A lightweight, modular, cross-platform desktop web browser for Linux and Windows.

## Project direction

LightBrowser is being developed in C++17 with Qt 6 and CMake. Version 1 targets Qt WebEngine. The UI is designed to depend on an abstract rendering interface so future backends can be evaluated independently.

The primary Linux targets are **Debian, Linux Mint, and Linux Mint Debian Edition (LMDE)**. Windows is also a supported development target.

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

## Roadmap

- **Version 1:** Qt WebEngine, core browser UI, tabs, navigation, settings, Czech localization, and a clearly scoped basic ad blocker.
- **Version 2:** evaluate WebKit, improve extension security and tab/session management.
- **Version 3:** evaluate Gecko, themes, RSS/reader features, and profile management.

These are goals, not claims that the features are already implemented.

## Build prerequisites

- CMake 3.21 or newer
- C++17 compiler
- Qt 6 with Widgets and WebEngineWidgets

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

## Current status

Initial repository setup. The first milestone is a small, buildable Qt WebEngine browser with a backend abstraction. Features will be added in verified increments; roadmap entries do not imply implementation or test completion.

## Licensing

Original LightBrowser code is intended for GPL-3.0-or-later. Qt and third-party components retain their own licenses. See docs/LICENSING.md and verify the exact obligations for the Qt distribution and dependencies before redistribution.
