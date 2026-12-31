# LightBrowser

A lightweight, modular, cross-platform desktop web browser for Linux and Windows.

## Project direction

LightBrowser is being developed in C++17 with Qt 6 and CMake. Version 1 targets Qt WebEngine. The UI is designed to depend on an abstract rendering interface so future backends can be evaluated independently.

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

Original LightBrowser code is intended for GPL-3.0-or-later. Qt and third-party components retain their own licenses. See `docs/LICENSING.md` and verify the exact obligations for the Qt distribution and dependencies before redistribution.
