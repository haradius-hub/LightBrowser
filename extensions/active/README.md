# Active extensions

This directory is the only extension category scanned by the ordinary JavaScript extension manager.

Each functional extension lives in its own subdirectory and uses the versioned LightBrowser manifest/API. Extensions are opt-in, permission-aware, and engine-neutral. They must not be granted native C++ execution or unrestricted access to browser internals.

See [the extension authoring and security model](../../docs/EXTENSIONS.md).
