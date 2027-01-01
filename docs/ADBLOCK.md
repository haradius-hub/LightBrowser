# Ad blocking

## Security and package separation

LightBrowser's ad blocker is a browser-core network-filter capability, not a general-purpose JavaScript extension. Its user-facing active integration belongs under `extensions/active/adblock/`; filter data belongs under `extensions/passive/adblock/`. Passive filter files are untrusted data and are never evaluated as code.

The active package may request only the narrowly scoped `network-filter` capability. Enabling an add-on package does not itself authorize JavaScript execution. The initial ad blocker should use browser-core code and the Qt WebEngine request-interception API; it must not depend on running third-party JavaScript to enforce network rules.

## Initial parser scope

The first parser intentionally supports only:
- hosts-file entries mapped to `0.0.0.0`, `127.0.0.1`, `::`, or `::1`;
- exact-domain Adblock Plus rules in the form `||example.com^`;
- matching the listed domain and its subdomains for HTTP and HTTPS requests.

It rejects wildcard, path, exception, cosmetic, scriptlet, regular-expression, and option syntax rather than guessing how to interpret it. It applies strict file-size, line-count, and line-length bounds and requires valid UTF-8. A failed reload leaves the last successfully loaded rule set intact.

This is not yet a full EasyList/Adblock Plus implementation. Filter-list compatibility must be expanded deliberately, with parser tests for every supported rule type.

## Integrated request blocking

The interceptor is attached to Qt WebEngine's default profile. The Privacy menu exposes a persistent Block ads switch. On startup and after closing the extension manager, the browser revalidates enabled passive packages and loads their `.txt` resources as filter lists. Multiple lists are supported; replacement is atomic, and any invalid list leaves the previous active rules intact. Blocking remains off unless the user enables it and at least one enabled passive package provides a supported list. The parser still supports only hosts entries and exact `||domain^` rules—not full EasyList syntax.

## Remaining integration

- Validate passive package manifests and referenced filter resources before loading.
- Load only explicitly enabled passive packages.
- Require the active AdBlock integration to be explicitly enabled by the user.
- Attach a request interceptor to the browser's Qt WebEngine profile and block only requests matched by the compiled rules.
- Provide a visible enable/disable control and a clear indication when filtering is active.
- Keep allowlisting and per-site exceptions out of the first implementation until their precedence and security behavior are tested.
