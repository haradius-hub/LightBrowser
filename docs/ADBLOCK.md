# Ad blocking

## Security and package separation

LightBrowser's ad blocker is a browser-core network-filter capability, not a general-purpose JavaScript extension. Its user-facing active integration belongs under `extensions/active/adblock/`; filter data belongs under `extensions/passive/adblock/`. Passive filter files are untrusted data and are never evaluated as code.

The filter engine is built into browser-core code and does not execute third-party JavaScript. Data packages must use the `adblock` or `adblock-*` package ID prefix. Their manifests are revalidated before the browser reads `.txt` resources; the manifest validator enforces package-relative paths and rejects symlinks. The user must separately enable the package and the browser-level Privacy switch.

## Initial parser scope

The first parser intentionally supports only:
- hosts-file entries mapped to `0.0.0.0`, `127.0.0.1`, `::`, or `::1`, including multiple aliases and trailing comments on one line;
- exact-domain Adblock Plus rules in the form `||example.com^`;
- matching the listed domain and its subdomains for HTTP and HTTPS requests.

It rejects wildcard, path, exception, cosmetic, scriptlet, regular-expression, and option syntax rather than guessing how to interpret it. It applies strict file-size, line-count, and line-length bounds and requires valid UTF-8. A failed reload leaves the last successfully loaded rule set intact.

This is not yet a full EasyList/Adblock Plus implementation. Filter-list compatibility must be expanded deliberately, with parser tests for every supported rule type.

## Integrated request blocking

The interceptor is attached to Qt WebEngine's default profile. The Privacy menu exposes a persistent Block ads switch. On startup and after closing the extension manager, the browser revalidates enabled passive packages and loads their `.txt` resources as filter lists. Multiple lists are supported; replacement is atomic, and any invalid list leaves the previous active rules intact. Blocking remains off unless the user enables it and at least one enabled passive package provides a supported list. The parser still supports only hosts entries and exact `||domain^` rules—not full EasyList syntax.

## Remaining work

- Expand the parser deliberately toward common EasyList syntax, with tests for every supported rule type.
- Add reviewed, attributed filter-list packages and a safe update mechanism with integrity verification.
- Add clear per-site status and, later, carefully specified exceptions/allowlisting.
