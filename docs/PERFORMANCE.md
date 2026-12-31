# Performance target and benchmark plan

## Goal

The engineering goal is for LightBrowser to use fewer resources than Falkon in comparable everyday scenarios. This is a target to verify, not a current performance claim.

## Fair comparison rules

- Test LightBrowser and Falkon on the same physical machine and operating system.
- Use the same Qt/WebEngine generation where practical; record versions when they differ.
- Use the same profile state, cache state, window size, zoom, and test pages.
- Disable unrelated extensions in both browsers. Record any unavoidable differences.
- Repeat each scenario at least three times after a clean start and report the median.

## Scenarios

1. One new tab, idle for five minutes.
2. Three tabs loading the same fixed set of representative pages, then idle for five minutes.
3. Ten tabs with a fixed page set, then idle for five minutes.
4. Close all but one tab and measure memory after a further five minutes.

## Metrics

- Aggregate memory for the browser and its child processes. Prefer proportional set size (PSS) on Linux; do not compare only the main GUI process.
- Startup time from launch to a usable window.
- Idle CPU usage over a fixed five-minute interval.
- Optional: peak memory while loading the fixed page set.

Record OS release, kernel, CPU, RAM, Qt version, WebEngine/Chromium version, browser version, and page list with every result.

## Design constraints

- Avoid background daemons and permanent helper processes.
- Do not preload hidden tabs or launch unnecessary services.
- Keep default UI and bundled functionality small.
- Do not trade away security or web compatibility merely to lower a benchmark number.
- Tab suspension must preserve URL and session/history information where possible, and document what cannot be restored. Replacing a page with about:blank is not considered a correct suspension implementation.

## Acceptance

Do not claim LightBrowser is lighter than Falkon until repeatable measurements show an improvement in the agreed scenarios. Publish raw measurements and the test environment with any comparison.
