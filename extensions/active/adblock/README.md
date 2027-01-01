# Active AdBlock integration

The first AdBlock implementation is a trusted browser-core capability and does not require or execute an active JavaScript extension. The browser's Privacy → Block ads control activates this built-in capability, while filter data is supplied by separately enabled passive packages.

This directory is reserved for a future optional extension-facing integration, if a safe permission-aware API is needed. It must not be required for network filtering and must never execute filter-list contents as code.

Any future active integration may request only the narrowly scoped `network-filter` capability. It must not disable TLS validation or bypass browser security boundaries.
