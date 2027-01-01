# Ad blocker filter data

This directory documents the data-only package convention for LightBrowser's built-in AdBlock capability. Installable package IDs must be `adblock` or start with `adblock-`; the package manifest must declare type `passive` and list filter files in its `resources` array.

The browser revalidates the manifest and reads only `.txt` resources from explicitly enabled packages. Filter files are untrusted data and are never executed.

The current parser supports hosts-file entries mapped to `0.0.0.0`, `127.0.0.1`, `::`, or `::1`, plus exact-domain rules of the form `||example.com^`. It does not yet support the full EasyList/Adblock Plus syntax. Unsupported rules cause the list to be rejected rather than partially interpreted.

Third-party lists need source attribution, compatible licensing, integrity verification, and a reviewed update path before distribution.
